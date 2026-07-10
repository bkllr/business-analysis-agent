"""
智能问数 API - POST /api/query/natural
自然语言 → 指标数据 → 图表

一期实现 IQ-01 ~ IQ-06：
- IQ-01: 自然语言 → 指标+图表，简单查询≤2s
- IQ-02: 多轮对话上下文，保持3轮
- IQ-03: 排名分析，条形图+表格
- IQ-04: 省-地市权限强制过滤
- IQ-05: 查询逻辑透明（SQL摘要+数据来源） ★ 本次新增
- IQ-06: 无法识别时推荐相近指标 ★ 本次增强
"""
from datetime import datetime
from typing import List
from collections import defaultdict
from fastapi import APIRouter, Depends
from sqlalchemy.orm import Session
from sqlalchemy import func

from ..database import get_db
from ..models import User, IndicatorWideTable, IndicatorDef
from ..schemas import (
    ApiResponse, NaturalQueryRequest, NaturalQueryResponse,
    ChartData, ChartSeries, ChartAnnotation, QueryLogic
)
from ..auth import get_current_user
from ..middleware.geo_filter import apply_province_filter
from ..llm import parse_query, append_round, get_context
from ..chat_history_store import append_user_history, search_user_history
from ..config import get_settings

router = APIRouter(prefix="/api/query", tags=["智能问数"])
settings = get_settings()


def _get_indicator_info(db: Session, code: str) -> dict:
    """获取指标完整信息，返回 {name, unit, source_desc, calc_expression}"""
    if db and code:
        ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
        if ind:
            return {
                "name": ind.name or code,
                "unit": ind.unit or "",
                "source_desc": ind.source_desc or "",
                "calc_expression": ind.calc_expression or "",
            }
    return {"name": code or "未知指标", "unit": "", "source_desc": "", "calc_expression": ""}


def _get_indicator_name(db: Session, code: str) -> str:
    """获取指标中文名"""
    return _get_indicator_info(db, code)["name"]


def _find_similar_indicators(db: Session, keyword: str, limit: int = 5) -> List[dict]:
    """IQ-06: 在指标库中搜索名称相近的指标"""
    if not db or not keyword:
        return []
    # 先精确 LIKE，再全表取回做模糊比对
    candidates = db.query(IndicatorDef).filter(
        IndicatorDef.is_active == True,
        IndicatorDef.name.contains(keyword[:2])
    ).limit(20).all()

    if not candidates:
        candidates = db.query(IndicatorDef).filter(
            IndicatorDef.is_active == True
        ).limit(20).all()

    from difflib import SequenceMatcher
    scored = []
    for ind in candidates:
        score = SequenceMatcher(None, keyword, ind.name).ratio()
        if score > 0.3:
            scored.append((score, ind))
    scored.sort(key=lambda x: -x[0])
    return [{"code": ind.code, "name": ind.name, "unit": ind.unit or ""}
            for _, ind in scored[:limit]]


def _build_suggestions(indicator_code: str, db: Session = None,
                       indicator_keyword: str = "",
                       action: str = "query",
                       province_name: str = "") -> List[str]:
    """根据指标和上下文生成推荐追问"""
    suggestions_map = {
        "revenue":            ["营收同比增速如何？", "各省营收排名", "近6个月营收趋势"],
        "user_count":         ["5G用户数同比增长", "各省用户数排名", "用户数月环比"],
        "arpu":               ["ARPU值变化趋势", "各省ARPU排名"],
        "broadband_revenue":  ["宽带业务收入趋势", "各省宽带收入对比"],
        "5g_user_count":      ["5G用户渗透率", "5G用户增长趋势"],
        "complaint_count":    ["投诉率同比如何？", "各省投诉排名"],
        "fault_order_count":  ["故障工单超时率", "各省故障排名"],
        "kpi_completion":     ["KPI同比变化", "各省KPI完成率排名"],
    }
    base = suggestions_map.get(indicator_code, [
        "查看营收指标", "查看用户数指标", "查看ARPU值",
    ])
    if province_name:
        base.insert(0, f"{province_name}同比情况如何？")
    return base[:3]


def _build_query_description(
    indicator_code: str, indicator_name: str,
    time_period: str, province_code: str,
    role: str, province_codes: List[str],
    action: str, limit: int = None,
) -> str:
    """构建人类可读的查询描述"""
    action_names = {
        "query": "查询", "compare_yoy": "同比分析", "compare_mom": "环比分析",
        "rank": "排名分析", "trend": "趋势分析", "proportion": "占比分析",
        "summary": "汇总概览",
    }
    act = action_names.get(action, "查询")
    desc = f"对【{indicator_name}】进行{act}"
    if time_period:
        desc += f"，时间范围：{time_period}"
    if province_code:
        desc += f"，地域：{province_code}"
    if limit:
        desc += f"，取前{limit}条"
    if role in ("group_admin", "platform_admin"):
        desc += "，数据范围：全国"
    elif province_codes:
        desc += f"，权限范围：{','.join(province_codes)}"
    return desc


def _build_sql_summary(
    indicator_code: str, time_period: str, province_code: str,
    role: str, province_codes: List[str],
    city_code: str = "", action: str = "query", limit: int = None,
) -> str:
    """构建 SQL 逻辑摘要（非真实 SQL，而是逻辑描述，用于 IQ-05 透明度展示）"""
    parts = [f"SELECT province_code, SUM(value) AS total"]
    parts.append(f"FROM indicator_wide_table")
    conditions = [f"WHERE indicator_code = '{indicator_code}'"]
    if time_period:
        periods = [p.strip() for p in str(time_period).replace("|", ",").split(",") if p.strip()]
        if len(periods) == 1:
            conditions.append(f"  AND stat_period = '{periods[0]}'")
        else:
            cond_list = "', '".join(periods)
            conditions.append(f"  AND stat_period IN ('{cond_list}')")
    if province_code:
        provs = [p.strip() for p in str(province_code).replace("|", ",").split(",") if p.strip()]
        if len(provs) == 1:
            conditions.append(f"  AND province_code = '{provs[0]}'")
        else:
            cond_list = "', '".join(provs)
            conditions.append(f"  AND province_code IN ('{cond_list}')")
    if city_code:
        conditions.append(f"  AND city_code = '{city_code}'")
    # 权限过滤说明
    from ..middleware.geo_filter import GROUP_LEVEL_ROLES
    try:
        from ..models.orm_models import UserRole
        role_enum = UserRole(role)
    except ValueError:
        role_enum = None
    if role_enum and role_enum not in GROUP_LEVEL_ROLES and province_codes:
        cond_list = "', '".join(province_codes)
        conditions.append(f"  -- [权限过滤] AND province_code IN ('{cond_list}')")
    elif role_enum and role_enum in GROUP_LEVEL_ROLES:
        conditions.append(f"  -- [权限] 集团角色，无地理限制")

    parts.extend(conditions)
    if action == "trend":
        parts.append("GROUP BY stat_period")
        parts.append("ORDER BY stat_period")
    else:
        parts.append("GROUP BY province_code")
        if action == "rank":
            parts.append("ORDER BY total DESC")
    if limit:
        parts.append(f"LIMIT {limit}")
    return "\n".join(parts)


def _query_indicator(
    db: Session,
    indicator_code: str,
    time_period: str,
    province_code: str,
    role: str,
    province_codes: List[str],
    action: str,
    city_code: str = "",
    limit: int = None,
) -> tuple:
    """执行指标查询，支持多时间段、多省份、城市过滤"""
    query = db.query(IndicatorWideTable).filter(
        IndicatorWideTable.indicator_code == indicator_code,
    )

    # 时间过滤
    if time_period:
        periods = [p.strip() for p in str(time_period).replace("|", ",").split(",") if p.strip()]
        if len(periods) == 1:
            query = query.filter(IndicatorWideTable.stat_period == periods[0])
        elif len(periods) > 1:
            query = query.filter(IndicatorWideTable.stat_period.in_(periods))

    # 省份过滤
    if province_code:
        provs = [p.strip() for p in str(province_code).replace("|", ",").split(",") if p.strip()]
        if len(provs) == 1:
            query = query.filter(IndicatorWideTable.province_code == provs[0])
        elif len(provs) > 1:
            query = query.filter(IndicatorWideTable.province_code.in_(provs))

    # 城市过滤
    if city_code:
        query = query.filter(IndicatorWideTable.city_code == city_code)

    # 服务端地理权限强制过滤
    query = apply_province_filter(query, IndicatorWideTable, role, province_codes)

    rows = query.all()
    return rows


def _infer_chart_type(rows: list, action: str, indicator_name: str) -> str:
    """
    数据驱动的图表类型推断。
    优先级：action > 数据特征

    决策逻辑：
    - action=trend 且多时间段     → line
    - action=rank                  → horizontal_bar
    - action=proportion            → pie（2-8 类）
    - action=query 且单值'率'结尾  → gauge
    - action=query 且多类别        → bar
    - action=query 且单类别        → bar（单值标注）
    - 默认                        → bar
    """
    # 按 stat_period 去重统计时间段数
    periods = set(r.stat_period for r in rows)
    # 按 province_code 去重统计地区数
    provinces = set(r.province_code for r in rows)
    n_periods = len(periods)
    n_provinces = len(provinces)
    n_rows = len(rows)

    if action == "trend" and n_periods > 1:
        return "line"
    if action == "rank":
        return "horizontal_bar"
    if action == "proportion":
        return "pie"
    if action == "query" and n_rows == 1 and indicator_name.endswith("率"):
        return "gauge"
    
    province_set = set(r.province_code for r in rows)
    period_set = set(r.stat_period for r in rows)
    if action == "query" and len(province_set) > 1 and len(period_set) <= 2:
        return "horizontal_bar"
    
    return "bar"


def _build_chart(rows: list, action: str, indicator_code: str,
                 chart_type_override: str = None, db: Session = None) -> ChartData:
    """根据查询结果和图表类型构建 ChartData"""
    if not rows:
        return None

    info = _get_indicator_info(db, indicator_code)
    indicator_name = info["name"]
    unit = info["unit"]

    _PROV_CODE_TO_NAME = {
        "BJ":"北京","SH":"上海","TJ":"天津","CQ":"重庆",
        "HE":"河北","SX":"山西","NM":"内蒙古","LN":"辽宁","JL":"吉林","HL":"黑龙江",
        "JS":"江苏","ZJ":"浙江","AH":"安徽","FJ":"福建","JX":"江西","SD":"山东","HA":"河南",
        "HB":"湖北","HN":"湖南","GD":"广东","GX":"广西","HI":"海南",
        "SC":"四川","GZ":"贵州","YN":"云南","XZ":"西藏",
        "SN":"陕西","GS":"甘肃","QH":"青海","NX":"宁夏","XJ":"新疆"
    }

    def _province_name(code: str) -> str:
        return _PROV_CODE_TO_NAME.get(code, code)

    # 确定图表类型
    chart_type = chart_type_override or _infer_chart_type(rows, action, indicator_name)

    # 异常检测
    threshold = settings.anomaly_threshold_pct / 100.0
    annotations = []

    # 按图表类型构建
    if chart_type == "line":
        # 检测是否多省份对比（每个省份各自一条折线）
        province_set = set(r.province_code for r in rows)
        if len(province_set) > 1:
            # 多省份：按省份分组，各自生成折线
            period_set = sorted(set(r.stat_period for r in rows))
            labels = period_set
            series_list = []
            for prov in sorted(province_set):
                prov_rows = [r for r in rows if r.province_code == prov]
                # 按 stat_period 建立映射，缺失月份补 None
                period_map = {r.stat_period: round(r.value, 2) for r in prov_rows}
                values = [period_map.get(p, None) for p in period_set]
                # None 会导致折线断点，用 0 代替并标注
                clean_values = [v if v is not None else 0.0 for v in values]
                series_list.append(ChartSeries(name=_province_name(prov), data=clean_values))
            return ChartData(
                type="line", title=f"{indicator_name} 趋势对比",
                labels=labels, series=series_list, unit=unit,
            )
        else:
            # 单省份：原有逻辑
            rows_sorted = sorted(rows, key=lambda r: r.stat_period)
            labels = [r.stat_period for r in rows_sorted]
            values = [round(r.value, 2) for r in rows_sorted]
            # 趋势异常标注
            for i in range(1, len(values)):
                if values[i - 1] != 0:
                    change = (values[i] - values[i - 1]) / abs(values[i - 1])
                    if abs(change) > threshold:
                        annotations.append(ChartAnnotation(
                            index=i, label=f"{'↑' if change > 0 else '↓'}{abs(change)*100:.1f}%",
                            is_anomaly=True
                        ))
            return ChartData(
                type="line", title=f"{indicator_name} 趋势",
                labels=labels, series=[ChartSeries(name=indicator_name, data=values)],
                unit=unit, annotations=annotations,
            )

    elif chart_type == "horizontal_bar":
        prov_total = defaultdict(float)
        for r in rows:
            prov_total[r.province_code] += r.value
        
        sorted_provs = sorted(prov_total.items(), key=lambda x: -x[1])
        labels = [_province_name(p[0]) for p in sorted_provs]
        values = [round(p[1], 2) for p in sorted_provs]
        return ChartData(
            type="horizontal_bar", title=f"{indicator_name} 排名",
            labels=labels, series=[ChartSeries(name=indicator_name, data=values)],
            unit=unit,
        )

    elif chart_type == "pie":
        labels = [_province_name(r.province_code) or r.city_code or r.stat_period for r in rows]
        values = [round(r.value, 2) for r in rows]
        return ChartData(
            type="pie", title=f"{indicator_name} 占比分布",
            labels=labels, series=[ChartSeries(name=indicator_name, data=values)],
            unit=unit,
        )

    elif chart_type == "gauge":
        value = rows[0].value if rows else 0.0
        return ChartData(
            type="gauge", title=f"{indicator_name}",
            labels=[indicator_name],
            series=[ChartSeries(name=indicator_name, data=[round(value, 2)])],
            unit=unit,
        )

    else:  # bar (default)
        labels = [_province_name(r.province_code) or r.city_code or r.stat_period for r in rows]
        values = [round(r.value, 2) for r in rows]
        # 列数 > 1 时做同比/环比检测标注
        if len(rows) > 1 and action in ("compare_yoy", "compare_mom", "query"):
            # 尝试从宽表中找同期数据做对比
            for i, r in enumerate(rows):
                prev_val = getattr(r, 'yoy_value', None) or getattr(r, 'prev_value', None)
                if prev_val and prev_val != 0:
                    change = (r.value - prev_val) / abs(prev_val)
                    if abs(change) > threshold:
                        annotations.append(ChartAnnotation(
                            index=i, label=f"{'↑' if change > 0 else '↓'}{abs(change)*100:.1f}%",
                            is_anomaly=True
                        ))
        return ChartData(
            type="bar", title=f"{indicator_name} - {rows[0].stat_period if rows else ''}",
            labels=labels, series=[ChartSeries(name=indicator_name, data=values)],
            unit=unit, annotations=annotations,
        )


@router.post("/natural")
def natural_query(
    req: NaturalQueryRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """自然语言查询接口 — 整合 IQ-01 ~ IQ-06"""
    # 1. 合并上下文
    server_ctx = get_context(req.session_id)
    client_ctx = [{"query": r.query, "result_summary": r.result_summary}
                  for r in req.context_rounds]
    history_matches = search_user_history(current_user.id, req.query_text, limit=3)
    history_ctx = []
    for item in history_matches:
        parsed_item = item.get("parsed") or {}
        parsed_summary = (
            f"历史结构化条件：指标={parsed_item.get('indicator_code') or ''}，"
            f"时间={parsed_item.get('time_period') or ''}，"
            f"地域={parsed_item.get('province_code') or ''}，"
            f"动作={parsed_item.get('action') or ''}"
        )
        history_ctx.append({
            "query": item.get("query_text", ""),
            "result_summary": f"{item.get('result_summary', '')}；{parsed_summary}",
        })
    merged_ctx = (history_ctx + server_ctx + client_ctx)[-5:]

    # 2. 语义解析
    # 快速路径：原文含多省+趋势/对比 → 手动构建，绕过LLM和所有导入
    _PROV_MAP = {"江苏":"JS","上海":"SH","北京":"BJ","广东":"GD","浙江":"ZJ","四川":"SC",
                 "湖北":"HB","湖南":"HN","山东":"SD","河南":"HA","安徽":"AH","福建":"FJ",
                 "江西":"JX","辽宁":"LN","吉林":"JL","黑龙江":"HL","陕西":"SN","山西":"SX",
                 "河北":"HE","内蒙古":"NM","云南":"YN","贵州":"GZ","广西":"GX","海南":"HI",
                 "新疆":"XJ","西藏":"XZ","甘肃":"GS","青海":"QH","宁夏":"NX","重庆":"CQ","天津":"TJ"}
    _IND_MAP = {"营收":"revenue","收入":"revenue","用户数":"user_count","用户":"user_count",
                "ARPU":"arpu","客户数":"customer_count","投诉":"complaint_count","宽带":"broadband_revenue",
                "5G":"5g_user_count","流量":"traffic_volume","工单":"fault_order_count","故障":"fault_order_count",
                "KPI":"kpi_completion","完成率":"kpi_completion"}
    raw_provs = [code for kw, code in _PROV_MAP.items() if kw in req.query_text]
    has_trend_kw = any(w in req.query_text for w in ["趋势", "走势", "变动"])
    has_compare = any(w in req.query_text for w in ["对比", "比较"])
    if len(raw_provs) >= 2 and (has_trend_kw or has_compare):
        # 完全手工构建，无任何外部依赖
        ind_code = "revenue"
        for kw, code in sorted(_IND_MAP.items(), key=lambda x: -len(x[0])):
            if kw in req.query_text:
                ind_code = code; break
        now = datetime.now()
        periods = []
        for i in range(3):
            y, m = now.year, now.month - i
            while m <= 0: y -= 1; m += 12
            periods.append(f"{y:04d}-{m:02d}")
        periods_str = ",".join(reversed(periods))
        parsed = {
            "indicator_code": ind_code, "indicator_keyword": "",
            "time_period": periods_str, "province_code": ",".join(raw_provs),
            "city_code": "", "action": "trend", "limit": None,
            "answer_text": f"正在对比{','.join(raw_provs)}近3个月{ind_code}趋势",
            "_confidence": 0.95, "_warnings": [], "_source": "fastpath_manual"
        }
    else:
        parsed = parse_query(req.query_text, merged_ctx)
    indicator_code = parsed.get("indicator_code") or ""
    indicator_keyword = parsed.get("indicator_keyword") or ""
    time_period    = parsed.get("time_period") or datetime.now().strftime("%Y-%m")
    province_code  = parsed.get("province_code") or ""
    city_code      = parsed.get("city_code") or ""
    action         = parsed.get("action") or "query"
    limit          = parsed.get("limit")
    answer_text    = parsed.get("answer_text") or ""
    confidence     = parsed.get("_confidence", 0.0)
    warnings       = parsed.get("_warnings", [])
    parse_source   = parsed.get("_source", "unknown")

    # 3. IQ-06: 指标未匹配 → 在指标库中搜索相近指标推荐
    similar_indicators = []
    if not indicator_code and indicator_keyword:
        similar_indicators = _find_similar_indicators(db, indicator_keyword)
    elif not indicator_code:
        # 完全没有识别到指标，用查询文本本身搜索
        similar_indicators = _find_similar_indicators(db, req.query_text)

    # 如果仍未匹配到指标，尝试用相近指标的第一个
    if not indicator_code and similar_indicators:
        indicator_code = similar_indicators[0]["code"]
        warnings.append(f"未精确匹配指标，已自动使用'{similar_indicators[0]['name']}'")
        confidence = min(confidence, 0.50)
    elif not indicator_code:
        indicator_code = "revenue"  # 终极兜底
        warnings.append("未能识别指标，已使用默认指标'营收'")
        confidence = 0.0

    parsed_for_history = dict(parsed)
    parsed_for_history.update({
        "indicator_code": indicator_code,
        "indicator_keyword": indicator_keyword,
        "time_period": time_period,
        "province_code": province_code,
        "city_code": city_code,
        "action": action,
        "limit": limit,
        "_confidence": confidence,
        "_source": parse_source,
    })

    # 4. 执行数据查询
    rows = _query_indicator(
        db, indicator_code, time_period, province_code,
        current_user.role.value, current_user.province_codes or [], action,
        city_code=city_code, limit=limit,
    )

    # 4b. 无数据时自动回退到数据库最新可用月份
    actual_time_period = time_period
    if not rows and time_period:
        from sqlalchemy import func as sqlfunc
        latest = db.query(sqlfunc.max(IndicatorWideTable.stat_period)).filter(
            IndicatorWideTable.indicator_code == indicator_code
        ).scalar()
        if latest and latest != time_period:
            actual_time_period = latest
            rows = _query_indicator(
                db, indicator_code, latest, province_code,
                current_user.role.value, current_user.province_codes or [], action,
                city_code=city_code, limit=limit,
            )
            if rows:
                warnings.append(f"{time_period}无数据，已自动使用最新数据({latest})")
                time_period = latest  # 后续提示用实际时间

    # 5. 构建图表
    chart = _build_chart(rows, action, indicator_code, db=db) if rows else None

    # 6. IQ-05: 构建查询逻辑透明度
    info = _get_indicator_info(db, indicator_code)
    query_logic = QueryLogic(
        description=_build_query_description(
            indicator_code, info["name"], time_period, province_code,
            current_user.role.value, current_user.province_codes or [],
            action, limit,
        ),
        sql_summary=_build_sql_summary(
            indicator_code, time_period, province_code,
            current_user.role.value, current_user.province_codes or [],
            city_code=city_code, action=action, limit=limit,
        ),
        indicator_name=info["name"],
        indicator_code=indicator_code,
        source_desc=info["source_desc"],
    )

    # 7. 保存上下文
    result_summary = f"查询了{info['name']}指标，{time_period}，共{len(rows)}条数据"
    append_round(req.session_id, req.query_text, result_summary)

    # 8. 构建推荐追问
    suggestions = _build_suggestions(indicator_code, db, indicator_keyword, action)

    # 9. 无数据时的友好提示（IQ-06）
    parse_warning = "; ".join(warnings) if warnings else ""
    if not rows:
        answer_text = (
            f"暂未找到 {time_period} 的 {info['name']} 数据。"
            f"请确认时间范围或尝试其他指标。"
        )
        if similar_indicators:
            sim_names = [s["name"] for s in similar_indicators[:3]]
            answer_text += f" 您是否想查询：{'、'.join(sim_names)}？"

    if not answer_text:
        answer_text = f"已查询 {info['name']}，{time_period}，共{len(rows)}条记录"

    try:
        append_user_history(
            user_id=current_user.id,
            session_id=req.session_id,
            query_text=req.query_text,
            assistant_text=answer_text,
            parsed=parsed_for_history,
            result_summary=result_summary,
        )
    except Exception:
        pass

    return ApiResponse.ok(
        NaturalQueryResponse(
            answer_text=answer_text,
            chart=chart,
            suggestions=suggestions[:3],
            query_logic=query_logic,
            confidence=confidence,
            parse_warning=parse_warning,
        ),
        suggestions=suggestions[:3],
    )
