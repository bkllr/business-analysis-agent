"""
智能分析 API - /api/analysis/*
提供同比、环比、趋势、排名、异常检测等分析能力。
"""
from datetime import datetime
from typing import List, Optional
from fastapi import APIRouter, Depends, HTTPException
from sqlalchemy.orm import Session
from sqlalchemy import func

from ..database import get_db
from ..models import User, IndicatorWideTable, IndicatorDef, IndicatorCategory, AnalysisTopic
from ..schemas import (
    ApiResponse, AnalyzeRequest, AnalysisItem, AnalysisResponse,
    ChartData, ChartSeries, ChartAnnotation,
    RootCauseRequest, RootCauseItem, RootCauseResponse,
    TopicSection, TopicInfo, TopicAnalysisRequest, TopicAnalysisResponse,
)
from ..auth import get_current_user
from ..middleware.geo_filter import apply_province_filter
from ..config import get_settings

router = APIRouter(prefix="/api/analysis", tags=["智能分析"])
settings = get_settings()


def _get_period_range(period: str, months: int = 6) -> List[str]:
    """根据基准月份返回前 N 个月的 period 列表（含基准月，降序）"""
    try:
        year, month = int(period[:4]), int(period[5:7])
    except (ValueError, IndexError):
        raise HTTPException(status_code=400, detail="period 格式应为 YYYY-MM")

    periods = []
    for i in range(months):
        y = year
        m = month - i
        while m <= 0:
            y -= 1
            m += 12
        periods.append(f"{y:04d}-{m:02d}")
    return periods


def _prev_year_period(period: str) -> str:
    """返回去年同期"""
    year, month = int(period[:4]), int(period[5:7])
    return f"{year - 1:04d}-{month:02d}"


def _prev_month_period(period: str) -> str:
    """返回上个月份"""
    year, month = int(period[:4]), int(period[5:7])
    if month == 1:
        return f"{year - 1:04d}-12"
    return f"{year:04d}-{month - 1:02d}"


def _next_month_period(period: str) -> str:
    """返回下个月份"""
    year, month = int(period[:4]), int(period[5:7])
    if month == 12:
        return f"{year + 1:04d}-01"
    return f"{year:04d}-{month + 1:02d}"


def _calc_change_rate(current: float, previous: float) -> Optional[float]:
    """计算变化率，previous 为 0 时返回 None"""
    if previous is None or previous == 0:
        return None
    return round((current - previous) / previous * 100, 2)


def _moving_average_forecast(values: List[float], horizon: int = 3, window: int = 3) -> List[float]:
    """轻量预测：滚动均值 + 简单趋势修正，适合小样本场景。"""
    if not values:
        return []
    history = [float(v) for v in values]
    forecasts = []
    for _ in range(horizon):
        recent = history[-window:] if len(history) >= window else history
        base = sum(recent) / len(recent)
        trend = 0.0
        if len(recent) >= 2:
            diffs = [recent[i] - recent[i - 1] for i in range(1, len(recent))]
            trend = sum(diffs) / len(diffs) * 0.5
        predicted = max(base + trend, 0.0)
        forecasts.append(round(predicted, 2))
        history.append(predicted)
    return forecasts


def _build_query(
    db: Session,
    indicator_code: str,
    periods: List[str],
    province_code: str,
    current_user: User,
    city_code: str = "",
):
    """构建带地理权限过滤的基础查询"""
    query = db.query(IndicatorWideTable).filter(
        IndicatorWideTable.indicator_code == indicator_code,
        IndicatorWideTable.stat_period.in_(periods),
    )
    if province_code:
        query = query.filter(IndicatorWideTable.province_code == province_code)
    if city_code:
        query = query.filter(IndicatorWideTable.city_code == city_code)
    query = apply_province_filter(
        query, IndicatorWideTable,
        current_user.role.value, current_user.province_codes or []
    )
    return query


def _smart_aggregate(rows: list, province_code: str = "") -> dict:
    """智能聚合：指定省份时按城市聚合，否则按省份聚合"""
    if province_code:
        # 按城市聚合
        result = {}
        for r in rows:
            key = r.city_code if r.city_code else r.province_code
            result[key] = result.get(key, 0.0) + r.value
        return result
    else:
        # 按省份聚合
        result = {}
        for r in rows:
            result[r.province_code] = result.get(r.province_code, 0.0) + r.value
        return result


def _get_indicator_unit(db: Session, indicator_code: str) -> str:
    """获取指标单位"""
    ind = db.query(IndicatorDef).filter(IndicatorDef.code == indicator_code).first()
    return ind.unit if ind else ""


def _aggregate_by_province(rows: list) -> dict:
    """按 province_code 聚合 value"""
    result = {}
    for r in rows:
        result[r.province_code] = result.get(r.province_code, 0.0) + r.value
    return result


def _aggregate_by_city(rows: list) -> dict:
    """按 city_code 聚合 value"""
    result = {}
    for r in rows:
        key = r.city_code or r.province_code
        result[key] = result.get(key, 0.0) + r.value
    return result


def _get_indicator_name(db: Session, code: str) -> str:
    """获取指标中文名，找不到则返回 code"""
    if db:
        ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
        if ind and ind.name:
            return ind.name
    return code


def _get_indicator_unit(db: Session, code: str) -> str:
    if db:
        ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
        if ind:
            return ind.unit
    return ""


def _build_line_chart(items: List[AnalysisItem], indicator_name: str, unit: str) -> ChartData:
    """根据趋势 items 构建折线图"""
    labels = [item.label for item in items]
    values = [item.current for item in items]
    annotations = [
        ChartAnnotation(index=i, label=item.label, is_anomaly=item.anomaly_flag)
        for i, item in enumerate(items) if item.anomaly_flag
    ]
    return ChartData(
        type="line",
        title=f"{indicator_name} 趋势分析",
        labels=labels,
        series=[ChartSeries(name=indicator_name, data=values)],
        unit=unit,
        annotations=annotations,
    )


def _build_horizontal_bar_chart(
    items: List[AnalysisItem], indicator_name: str, unit: str, dimension: str
) -> ChartData:
    """构建横向柱状图"""
    sorted_items = sorted(items, key=lambda x: x.current, reverse=True)
    labels = [item.label for item in sorted_items]
    values = [item.current for item in sorted_items]
    return ChartData(
        type="horizontal_bar",
        title=f"{indicator_name} {dimension}排名",
        labels=labels,
        series=[ChartSeries(name=indicator_name, data=values)],
        unit=unit,
    )


@router.post("/yoy")
def analyze_yoy(
    req: AnalyzeRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """同比分析：对比本期与去年同期"""
    prev_period = _prev_year_period(req.period)
    rows = _build_query(
        db, req.indicator_code, [req.period, prev_period],
        req.province_code, current_user, req.city_code,
    ).all()

    current_map = _smart_aggregate([r for r in rows if r.stat_period == req.period], req.province_code)
    previous_map = _smart_aggregate([r for r in rows if r.stat_period == prev_period], req.province_code)

    dimension = "城市" if req.province_code else "省份"
    items = []
    for code in sorted(current_map.keys()):
        current = current_map.get(code, 0.0)
        previous = previous_map.get(code)
        change_rate = _calc_change_rate(current, previous) if previous is not None else None
        anomaly_flag = change_rate is not None and abs(change_rate) > settings.anomaly_threshold_pct
        items.append(AnalysisItem(
            label=code,
            current=round(current, 2),
            previous=round(previous, 2) if previous is not None else None,
            change_rate=change_rate,
            anomaly_flag=anomaly_flag,
        ))

    unit = _get_indicator_unit(db, req.indicator_code)
    ind_name = _get_indicator_name(db, req.indicator_code)
    chart = _build_horizontal_bar_chart(items, ind_name, unit, dimension) if items else None

    scope = f"{req.province_code}" if req.province_code else "全国"
    return ApiResponse.ok(AnalysisResponse(
        type="yoy",
        title=f"{ind_name} 同比分析（{scope} {req.period} vs {prev_period}）",
        items=items,
        chart=chart,
    ))


@router.post("/mom")
def analyze_mom(
    req: AnalyzeRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """环比分析：对比本期与上月"""
    prev_period = _prev_month_period(req.period)
    rows = _build_query(
        db, req.indicator_code, [req.period, prev_period],
        req.province_code, current_user, req.city_code,
    ).all()

    current_map = _smart_aggregate([r for r in rows if r.stat_period == req.period], req.province_code)
    previous_map = _smart_aggregate([r for r in rows if r.stat_period == prev_period], req.province_code)

    dimension = "城市" if req.province_code else "省份"
    items = []
    for code in sorted(current_map.keys()):
        current = current_map.get(code, 0.0)
        previous = previous_map.get(code)
        change_rate = _calc_change_rate(current, previous) if previous is not None else None
        anomaly_flag = change_rate is not None and abs(change_rate) > settings.anomaly_threshold_pct
        items.append(AnalysisItem(
            label=code,
            current=round(current, 2),
            previous=round(previous, 2) if previous is not None else None,
            change_rate=change_rate,
            anomaly_flag=anomaly_flag,
        ))

    unit = _get_indicator_unit(db, req.indicator_code)
    ind_name = _get_indicator_name(db, req.indicator_code)
    chart = _build_horizontal_bar_chart(items, ind_name, unit, dimension) if items else None

    scope = f"{req.province_code}" if req.province_code else "全国"
    return ApiResponse.ok(AnalysisResponse(
        type="mom",
        title=f"{ind_name} 环比分析（{scope} {req.period} vs {prev_period}）",
        items=items,
        chart=chart,
    ))


@router.post("/trend")
def analyze_trend(
    req: AnalyzeRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """趋势分析：最近6个月"""
    periods = _get_period_range(req.period, months=6)
    rows = _build_query(
        db, req.indicator_code, periods,
        req.province_code, current_user,
    ).all()

    # 按月份聚合
    period_map = {}
    for r in rows:
        period_map[r.stat_period] = period_map.get(r.stat_period, 0.0) + r.value

    items = []
    for period in periods:
        value = period_map.get(period)
        items.append(AnalysisItem(
            label=period,
            current=round(value, 2) if value is not None else 0.0,
            previous=None,
            change_rate=None,
            anomaly_flag=False,
        ))

    # 按时间正序
    items = list(reversed(items))

    unit = _get_indicator_unit(db, req.indicator_code)
    chart = _build_line_chart(items, _get_indicator_name(db, req.indicator_code), unit) if items else None

    return ApiResponse.ok(AnalysisResponse(
        type="trend",
        title=f"{_get_indicator_name(db, req.indicator_code)} 近6个月趋势",
        items=items,
        chart=chart,
    ))


@router.post("/forecast")
def analyze_forecast(
    req: AnalyzeRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """轻量趋势预警：近12个月实际值 + 未来3个月移动平均预测。"""
    latest_period = req.period
    if not latest_period:
        latest_period = db.query(func.max(IndicatorWideTable.stat_period)).filter(
            IndicatorWideTable.indicator_code == req.indicator_code
        ).scalar()
    if not latest_period:
        raise HTTPException(status_code=404, detail="暂无可用于预测的历史数据")

    periods = list(reversed(_get_period_range(latest_period, months=12)))
    rows = _build_query(
        db, req.indicator_code, periods,
        req.province_code, current_user, req.city_code,
    ).all()

    period_map = {}
    for r in rows:
        period_map[r.stat_period] = period_map.get(r.stat_period, 0.0) + r.value

    actual_items = []
    actual_values = []
    for period in periods:
        if period not in period_map:
            continue
        value = round(period_map[period], 2)
        actual_values.append(value)
        actual_items.append(AnalysisItem(
            label=period,
            current=value,
            previous=None,
            change_rate=None,
            anomaly_flag=False,
        ))

    if len(actual_values) < 3:
        raise HTTPException(status_code=400, detail="历史数据少于3期，暂无法生成趋势预警")

    forecasts = _moving_average_forecast(actual_values, horizon=3, window=3)
    baseline_values = actual_values[-3:]
    baseline = sum(baseline_values) / len(baseline_values)
    threshold = settings.anomaly_threshold_pct

    forecast_items = []
    forecast_period = actual_items[-1].label
    for value in forecasts:
        forecast_period = _next_month_period(forecast_period)
        change_rate = _calc_change_rate(value, baseline)
        is_anomaly = change_rate is not None and abs(change_rate) > threshold
        forecast_items.append(AnalysisItem(
            label=forecast_period,
            current=round(value, 2),
            previous=round(baseline, 2),
            change_rate=change_rate,
            anomaly_flag=is_anomaly,
        ))

    ind_name = _get_indicator_name(db, req.indicator_code)
    unit = _get_indicator_unit(db, req.indicator_code)
    items = actual_items + forecast_items
    chart = ChartData(
        type="line",
        title=f"{ind_name} 实际 vs 预测",
        labels=[item.label for item in items],
        series=[
            ChartSeries(name="实际值", data=[item.current for item in actual_items]),
            ChartSeries(name="预测值", data=[item.current for item in forecast_items]),
        ],
        unit=unit,
        annotations=[
            ChartAnnotation(index=len(actual_items) + i, label="预警", is_anomaly=True)
            for i, item in enumerate(forecast_items)
            if item.anomaly_flag
        ],
    )

    return ApiResponse.ok(AnalysisResponse(
        type="forecast",
        title=f"{ind_name} 轻量趋势预警（移动平均）",
        items=items,
        chart=chart,
    ))


@router.post("/ranking")
def analyze_ranking(
    req: AnalyzeRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """排名分析：按省份/地市维度排名"""
    rows = _build_query(
        db, req.indicator_code, [req.period],
        req.province_code, current_user, req.city_code,
    ).all()

    data_map = _smart_aggregate(rows, req.province_code)
    dimension = "城市" if req.province_code else "省份"

    items = []
    for code in sorted(data_map.keys()):
        items.append(AnalysisItem(
            label=code,
            current=round(data_map[code], 2),
            previous=None,
            change_rate=None,
            anomaly_flag=False,
        ))

    # 按数值降序给出排名
    items = sorted(items, key=lambda x: x.current, reverse=True)

    unit = _get_indicator_unit(db, req.indicator_code)
    ind_name = _get_indicator_name(db, req.indicator_code)
    scope = f"{req.province_code}" if req.province_code else "全国"
    chart = _build_horizontal_bar_chart(items, ind_name, unit, dimension) if items else None

    return ApiResponse.ok(AnalysisResponse(
        type="ranking",
        title=f"{ind_name} {scope}{dimension}排名（{req.period}）",
        items=items,
        chart=chart,
    ))


@router.post("/anomaly")
def analyze_anomaly(
    req: AnalyzeRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """异常检测：使用可配置阈值"""
    threshold = settings.anomaly_threshold_pct
    prev_period = _prev_year_period(req.period)
    rows = _build_query(
        db, req.indicator_code, [req.period, prev_period],
        req.province_code, current_user, req.city_code,
    ).all()

    current_map = _smart_aggregate([r for r in rows if r.stat_period == req.period], req.province_code)
    previous_map = _smart_aggregate([r for r in rows if r.stat_period == prev_period], req.province_code)

    dimension = "城市" if req.province_code else "省份"
    items = []
    for code in sorted(current_map.keys()):
        current = current_map.get(code, 0.0)
        previous = previous_map.get(code)
        change_rate = _calc_change_rate(current, previous) if previous is not None else None
        if change_rate is not None and abs(change_rate) > threshold:
            items.append(AnalysisItem(
                label=code,
                current=round(current, 2),
                previous=round(previous, 2) if previous is not None else None,
                change_rate=change_rate,
                anomaly_flag=True,
            ))

    unit = _get_indicator_unit(db, req.indicator_code)
    ind_name = _get_indicator_name(db, req.indicator_code)
    scope = f"{req.province_code}" if req.province_code else "全国"
    chart = _build_horizontal_bar_chart(items, ind_name, unit, f"异常{dimension}") if items else None

    return ApiResponse.ok(AnalysisResponse(
        type="anomaly",
        title=f"{ind_name} {scope}异常检测（{req.period}，阈值 ±{threshold}%）",
        items=items,
        chart=chart,
    ))


# ============================================================
# P1-1: 根因关联分析
# ============================================================
@router.post("/root-cause")
def analyze_root_cause(
    req: RootCauseRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """根因关联分析：异常指标在同分类下找变化方向一致的相关指标"""
    threshold = settings.anomaly_threshold_pct
    prev_period = _prev_year_period(req.period)

    target_rows = _build_query(
        db, req.indicator_code, [req.period, prev_period],
        req.province_code, current_user,
    ).all()
    t_cur = sum(r.value for r in target_rows if r.stat_period == req.period)
    t_prev = sum(r.value for r in target_rows if r.stat_period == prev_period)
    t_change = _calc_change_rate(t_cur, t_prev)
    ind_name = _get_indicator_name(db, req.indicator_code)

    is_anomaly = t_change is not None and abs(t_change) > threshold
    if not is_anomaly:
        return ApiResponse.ok(RootCauseResponse(
            target_indicator=ind_name, target_period=req.period,
            target_change_rate=round(t_change, 2) if t_change else None,
            anomaly_detected=False, root_causes=[],
        ))

    ind_cat = db.query(IndicatorDef.category_code).filter(
        IndicatorDef.code == req.indicator_code).scalar()
    siblings = db.query(IndicatorDef).filter(
        IndicatorDef.category_code == ind_cat,
        IndicatorDef.code != req.indicator_code,
        IndicatorDef.is_active == True,
    ).all()
    if not siblings:
        return ApiResponse.ok(RootCauseResponse(
            target_indicator=ind_name, target_period=req.period,
            target_change_rate=round(t_change, 2) if t_change else None,
            anomaly_detected=True, root_causes=[],
        ))

    from collections import defaultdict
    codes = [s.code for s in siblings]
    rows = db.query(IndicatorWideTable).filter(
        IndicatorWideTable.indicator_code.in_(codes),
        IndicatorWideTable.stat_period.in_([req.period, prev_period]),
    ).all()
    data = defaultdict(lambda: {"cur": 0.0, "prev": 0.0})
    for r in rows:
        k = r.indicator_code
        if r.stat_period == req.period: data[k]["cur"] += r.value
        else: data[k]["prev"] += r.value

    candidates = []
    t_dir = "up" if (t_change or 0) > 0 else "down"
    for s in siblings:
        d = data.get(s.code, {"cur": 0.0, "prev": 0.0})
        sc = _calc_change_rate(d["cur"], d["prev"])
        if sc is None or abs(sc) < threshold: continue
        if ("up" if sc > 0 else "down") != t_dir: continue
        mag = max(abs(t_change), abs(sc), 1.0)
        sim = max(0.0, min(1.0, 1.0 - abs(t_change - sc) / (2 * mag)))
        cat = db.query(IndicatorCategory.name).filter(
            IndicatorCategory.code == s.category_code).scalar() or ""
        candidates.append(RootCauseItem(
            indicator_code=s.code, indicator_name=s.name,
            category_name=cat, current_change_rate=round(sc, 2),
            correlation_score=round(sim, 3),
            anomaly_direction=t_dir,
            explanation=f"{s.name}同比{sc:+.1f}%，与{ind_name}({t_change:+.1f}%)同向",
        ))
    candidates.sort(key=lambda x: x.correlation_score, reverse=True)
    return ApiResponse.ok(RootCauseResponse(
        target_indicator=ind_name, target_period=req.period,
        target_change_rate=round(t_change, 2) if t_change else None,
        anomaly_detected=True, root_causes=candidates[: req.top_n],
    ))
# ============================================================
# P1-2: 涓撻鍒嗘瀽 鈥斺€?棰勫畾涔変富棰?+ 涓€閿鎸囨爣鍒嗘瀽
# ============================================================
@router.get("/topics")
def list_topics(
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """鍒楀嚭鎵€鏈夊彲鐢ㄧ殑涓撻鍒嗘瀽涓婚"""
    topics = db.query(AnalysisTopic).filter(AnalysisTopic.is_active == True).all()
    result = []
    for t in topics:
        sections = [TopicSection(
            type=s.get("type", "trend"),
            title=s.get("title", ""),
            indicator_code=s.get("indicator_code", ""),
        ) for s in (t.sections or [])]
        result.append(TopicInfo(
            id=t.id, code=t.code, name=t.name,
            description=t.description or "", sections=sections,
        ))
    return ApiResponse.ok(result)


@router.post("/topic")
def analyze_topic(
    req: TopicAnalysisRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """Analyze topic with predefined multi-indicator sections"""
    topic = db.query(AnalysisTopic).filter(
        AnalysisTopic.code == req.topic_code,
        AnalysisTopic.is_active == True,
    ).first()
    if not topic:
        raise HTTPException(status_code=404, detail=f"Topic {req.topic_code} not found")

    results = []
    for sec in (topic.sections or []):
        st = sec.get("type", "trend")
        ind = sec.get("indicator_code", "")
        ttl = sec.get("title", "")
        if not ind:
            continue
        try:
            if st == "trend":
                periods = _get_period_range(req.period, months=6)
                rows = _build_query(db, ind, periods, req.province_code, current_user).all()
                pm = {}
                for r in rows:
                    pm[r.stat_period] = pm.get(r.stat_period, 0.0) + r.value
                items = []
                for p in periods:
                    v = pm.get(p)
                    items.append(AnalysisItem(label=p, current=round(v, 2) if v else 0.0))
                items = list(reversed(items))
                unit = _get_indicator_unit(db, ind)
                iname = _get_indicator_name(db, ind)
                chart = _build_line_chart(items, iname, unit) if items else None
                results.append(AnalysisResponse(
                    type="trend", title=ttl or f"{iname} 6-month trend",
                    items=items, chart=chart))
            elif st == "ranking":
                rows = _build_query(db, ind, [req.period], req.province_code, current_user).all()
                dm = _smart_aggregate(rows, req.province_code)
                dim = "鍩庡競" if req.province_code else "鐪佷唤"
                items = sorted(
                    [AnalysisItem(label=c, current=round(v, 2)) for c, v in dm.items()],
                    key=lambda x: x.current, reverse=True)
                unit = _get_indicator_unit(db, ind)
                iname = _get_indicator_name(db, ind)
                chart = _build_horizontal_bar_chart(items, iname, unit, dim) if items else None
                results.append(AnalysisResponse(
                    type="ranking", title=ttl or f"{iname} {dim} ranking",
                    items=items, chart=chart))
            elif st == "yoy":
                pp = _prev_year_period(req.period)
                rows = _build_query(db, ind, [req.period, pp], req.province_code, current_user).all()
                cm = _smart_aggregate([r for r in rows if r.stat_period == req.period], req.province_code)
                pm = _smart_aggregate([r for r in rows if r.stat_period == pp], req.province_code)
                dim = "鍩庡競" if req.province_code else "鐪佷唤"
                items = []
                for c in sorted(cm.keys()):
                    cur = cm.get(c, 0.0)
                    prev = pm.get(c)
                    cr = _calc_change_rate(cur, prev) if prev else None
                    items.append(AnalysisItem(
                        label=c, current=round(cur, 2),
                        previous=round(prev, 2) if prev else None,
                        change_rate=cr,
                        anomaly_flag=cr is not None and abs(cr) > settings.anomaly_threshold_pct))
                unit = _get_indicator_unit(db, ind)
                iname = _get_indicator_name(db, ind)
                chart = _build_horizontal_bar_chart(items, iname, unit, dim) if items else None
                results.append(AnalysisResponse(
                    type="yoy", title=ttl or f"{iname} YoY analysis",
                    items=items, chart=chart))
        except Exception as e:
            logger.warning(f"Topic analysis section failed: {sec}, {e}")
            continue

    return ApiResponse.ok(TopicAnalysisResponse(
        topic_name=topic.name, period=req.period, sections=results))


# ============================================================
# P1-2: 专题分析 —— 预定义主题 + 一键多指标分析
# ============================================================
@router.get("/topics")
def list_topics(
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """List all available analysis topics"""
    topics = db.query(AnalysisTopic).filter(AnalysisTopic.is_active == True).all()
    result = []
    for t in topics:
        sections = [TopicSection(
            type=s.get("type", "trend"),
            title=s.get("title", ""),
            indicator_code=s.get("indicator_code", ""),
        ) for s in (t.sections or [])]
        result.append(TopicInfo(
            id=t.id, code=t.code, name=t.name,
            description=t.description or "", sections=sections,
        ))
    return ApiResponse.ok(result)


@router.post("/topic")
def analyze_topic(
    req: TopicAnalysisRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """专题分析：根据预定义主题一键完成多指标多维度分析"""
    topic = db.query(AnalysisTopic).filter(
        AnalysisTopic.code == req.topic_code,
        AnalysisTopic.is_active == True,
    ).first()
    if not topic:
        raise HTTPException(status_code=404, detail=f"专题 {req.topic_code} 不存在")

    results = []
    for sec in (topic.sections or []):
        st = sec.get("type", "trend")
        ind = sec.get("indicator_code", "")
        ttl = sec.get("title", "")
        if not ind:
            continue
        try:
            if st == "trend":
                periods = _get_period_range(req.period, months=6)
                rows = _build_query(db, ind, periods, req.province_code, current_user).all()
                pm = {}
                for r in rows:
                    pm[r.stat_period] = pm.get(r.stat_period, 0.0) + r.value
                items = []
                for p in periods:
                    v = pm.get(p)
                    items.append(AnalysisItem(label=p, current=round(v, 2) if v else 0.0))
                items = list(reversed(items))
                unit = _get_indicator_unit(db, ind)
                iname = _get_indicator_name(db, ind)
                chart = _build_line_chart(items, iname, unit) if items else None
                results.append(AnalysisResponse(
                    type="trend", title=ttl or f"{iname} 近6个月趋势",
                    items=items, chart=chart))
            elif st == "ranking":
                rows = _build_query(db, ind, [req.period], req.province_code, current_user).all()
                dm = _smart_aggregate(rows, req.province_code)
                dim = "城市" if req.province_code else "省份"
                items = sorted(
                    [AnalysisItem(label=c, current=round(v, 2)) for c, v in dm.items()],
                    key=lambda x: x.current, reverse=True)
                unit = _get_indicator_unit(db, ind)
                iname = _get_indicator_name(db, ind)
                chart = _build_horizontal_bar_chart(items, iname, unit, dim) if items else None
                results.append(AnalysisResponse(
                    type="ranking", title=ttl or f"{iname} {dim}排名",
                    items=items, chart=chart))
            elif st == "yoy":
                pp = _prev_year_period(req.period)
                rows = _build_query(db, ind, [req.period, pp], req.province_code, current_user).all()
                cm = _smart_aggregate([r for r in rows if r.stat_period == req.period], req.province_code)
                pm = _smart_aggregate([r for r in rows if r.stat_period == pp], req.province_code)
                dim = "城市" if req.province_code else "省份"
                items = []
                for c in sorted(cm.keys()):
                    cur = cm.get(c, 0.0)
                    prev = pm.get(c)
                    cr = _calc_change_rate(cur, prev) if prev else None
                    items.append(AnalysisItem(
                        label=c, current=round(cur, 2),
                        previous=round(prev, 2) if prev else None,
                        change_rate=cr,
                        anomaly_flag=cr is not None and abs(cr) > settings.anomaly_threshold_pct))
                unit = _get_indicator_unit(db, ind)
                iname = _get_indicator_name(db, ind)
                chart = _build_horizontal_bar_chart(items, iname, unit, dim) if items else None
                results.append(AnalysisResponse(
                    type="yoy", title=ttl or f"{iname} 同比分析",
                    items=items, chart=chart))
        except Exception as e:
            logger.warning(f"Topic analysis section failed: {sec}, {e}")
            continue

    return ApiResponse.ok(TopicAnalysisResponse(
        topic_name=topic.name, period=req.period, sections=results))
