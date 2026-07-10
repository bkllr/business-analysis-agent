"""
语义解析器 - 将自然语言转换为结构化查询参数

采用"LLM 优先 + 关键词兜底 + 模糊匹配增强"三层策略：
1. 有 API Key → 调用 LLM 做 JSON 结构化输出（最高精度）
2. LLM 失败/超时 → 降级到增强关键词 + 模糊匹配
3. 所有路径均输出置信度评分，供上游判断结果可靠性
"""
import json
import re
from datetime import datetime
from difflib import SequenceMatcher
from typing import Optional, Tuple
from openai import OpenAI
from ..config import get_settings

settings = get_settings()

# ============================================================
# LLM System Prompt
# ============================================================
# 可用指标代码列表（从 INDICATOR_KEYWORDS 映射表 + 数据库指标定义生成）
AVAILABLE_INDICATORS = {
    "revenue": "营收/收入/营业额",
    "net_profit": "净利润",
    "ebitda": "EBITDA",
    "arpu": "ARPU/户均收入",
    "operating_cost": "运营成本",
    "capex": "资本性支出",
    "user_count": "移动用户数/用户总量",
    "new_user_count": "新增移动用户",
    "churn_count": "流失用户数",
    "5g_user_count": "5G用户数",
    "5g_penetration": "5G渗透率",
    "broadband_user": "宽带用户数",
    "broadband_revenue": "宽带业务收入",
    "4g_base_station": "4G基站数",
    "5g_base_station": "5G基站数",
    "traffic_volume": "手机流量/数据流量",
    "channel_count": "实体渠道数",
    "online_ratio": "线上办理占比",
    "complaint_count": "投诉工单数/投诉量",
    "nps_score": "NPS满意度",
    "network_avail": "网络可用率",
    "fault_mttr": "故障平均修复时长",
    "customer_count": "政企客户数",
    "iptv_user": "IPTV用户数",
    "iot_connection": "物联网连接数",
    "idc_revenue": "IDC收入",
    "cloud_revenue": "云业务收入",
    "mobile_user_count": "移动用户",
    "dou": "DOU/户均流量",
    "complaint_rate": "投诉率",
    "fault_count": "故障数",
    "fault_order_count": "故障工单量",
    "install_migration_count": "装移机工单",
    "timeout_rate": "工单超时率",
    "fault_duration_avg": "故障处理时长",
    "network_quality": "网络质量",
    "drop_rate": "掉线率",
    "kpi_completion": "KPI完成率",
    "call_duration": "通话时长",
    "gov_enterprise_revenue": "政企收入",
}


def _build_system_prompt() -> str:
    """动态构建 System Prompt，包含可用指标列表"""
    indicator_list = "\n".join(
        f"    - {code}: {desc}" for code, desc in AVAILABLE_INDICATORS.items()
    )
    return f"""你是一个经营分析系统的智能助手，负责将用户的自然语言问题解析为结构化的查询参数。
以下是系统支持的指标代码列表：
{indicator_list}

请从用户输入中提取以下槽位信息，以 JSON 格式返回：
{{
    "indicator_code": "从上述列表中选择最匹配的指标代码，未知则为 null",
    "indicator_keyword": "用户原文中提到的指标关键词（如'收入''用户数'），用于后续模糊匹配",
    "time_period": "时间范围（如 2024-05。若涉及多个月份则用逗号分隔如 2024-04,2024-05。相对时间需换算：本月=当前月，上月=前一个月，去年=前一年同月）",
    "province_code": "省份代码（如 JS=江苏、GD=广东、ZJ=浙江。多个省份用逗号分隔如 JS,ZJ。未指定则返回 null）",
    "city_name": "城市名称（如'成都''南京'，未指定则为 null）",
    "action": "操作类型：query=查询数值, trend=趋势(含'对比X和Y的趋势'这类多省份趋势对比), compare_yoy=同比, compare_mom=环比, rank=排名(仅当用户明确说'排名''排行''前几'时), proportion=占比/构成, summary=汇总概览",
    "limit": "排名前N或限制条数（数字，无则为 null）",
    "answer_text": "对用户问题的友好自然语言回答（简短一句话）"
}}
注意：如果用户说'对比A和B的趋势'或'A和B近N个月XX对比'，action 应为 trend（不是 rank），province_code 应为所有提及省份的逗号连接。
只返回 JSON，不要其他文字。"""

# ============================================================
# 关键词映射表（增强版）
# ============================================================
INDICATOR_KEYWORDS = {
    # 收入类
    "营收": "revenue", "收入": "revenue", "营业额": "revenue",
    "云业务收入": "cloud_revenue", "云收入": "cloud_revenue",
    "宽带收入": "broadband_revenue", "宽带业务": "broadband_revenue",
    "IDC收入": "idc_revenue", "IDC": "idc_revenue",
    "政企收入": "gov_enterprise_revenue",
    # 用户类
    "用户数": "user_count", "用户总量": "user_count", "总用户": "user_count",
    "5G用户": "5g_user_count", "5G": "5g_user_count",
    "移动用户": "mobile_user_count",
    "宽带用户": "broadband_user_count",
    "客户数": "customer_count",
    # 价值类
    "ARPU": "arpu", "ARPU值": "arpu", "户均收入": "arpu",
    "DOU": "dou", "户均流量": "dou",
    # 业务量
    "流量": "traffic_volume", "数据流量": "traffic_volume",
    "通话时长": "call_duration",
    # 服务质量
    "投诉": "complaint_count", "投诉量": "complaint_count", "投诉率": "complaint_rate",
    "故障": "fault_count", "故障工单": "fault_order_count", "故障工单量": "fault_order_count",
    "装移机": "install_migration_count", "装移机工单": "install_migration_count",
    "超时率": "timeout_rate", "工单超时率": "timeout_rate",
    "故障处理时长": "fault_duration_avg",
    # 网络质量
    "网络质量": "network_quality", "掉线率": "drop_rate",
    # KPI
    "KPI": "kpi_completion", "KPI完成率": "kpi_completion", "完成率": "kpi_completion",
}

PROVINCE_KEYWORDS = {
    "江苏": "JS", "上海": "SH", "北京": "BJ", "广东": "GD",
    "浙江": "ZJ", "四川": "SC", "湖北": "HB", "湖南": "HN",
    "山东": "SD", "河南": "HA", "安徽": "AH", "福建": "FJ",
    "江西": "JX", "辽宁": "LN", "吉林": "JL", "黑龙江": "HL",
    "陕西": "SN", "山西": "SX", "河北": "HE", "内蒙古": "NM",
    "云南": "YN", "贵州": "GZ", "广西": "GX", "海南": "HI",
    "新疆": "XJ", "西藏": "XZ", "甘肃": "GS", "青海": "QH",
    "宁夏": "NX", "重庆": "CQ", "天津": "TJ",
}

# 省份中文名 → 代码（用于 API 返回）
PROVINCE_NAME_TO_CODE = PROVINCE_KEYWORDS

CITY_KEYWORDS = {
    "成都": "CD", "南京": "NJ", "杭州": "HZ", "广州": "GZ",
    "深圳": "SZ", "武汉": "WH", "长沙": "CS", "济南": "JN",
    "郑州": "ZZ", "合肥": "HF", "福州": "FZ", "南昌": "NC",
    "沈阳": "SY", "西安": "XA", "昆明": "KM", "贵阳": "GY",
}

TIME_PATTERN = re.compile(r"(\d{4})[-年](\d{1,2})月?")
RELATIVE_TIME = {
    "本月": 0, "这个月": 0, "当月": 0,
    "上月": -1, "上个月": -1,
    "去年": -12, "去年同期": -12,
    "今年": 0,
}


def _fuzzy_match_indicator(text: str) -> Tuple[Optional[str], Optional[str], float]:
    """
    模糊匹配指标：先精确关键词匹配，再对指标名做编辑距离模糊匹配。
    返回 (indicator_code, matched_keyword, confidence)。
    """
    # 第一层：精确关键词匹配（按关键词长度降序，优先匹配长关键词）
    sorted_keywords = sorted(INDICATOR_KEYWORDS.items(), key=lambda x: -len(x[0]))
    for kw, code in sorted_keywords:
        if kw in text:
            return code, kw, 0.95

    # 第二层：模糊匹配 — 提取可能的指标短语（2-4字连续子串）
    best_score = 0.0
    best_code = None
    best_kw = None
    for i in range(len(text)):
        for j in range(i + 2, min(i + 8, len(text) + 1)):
            fragment = text[i:j]
            for kw, code in INDICATOR_KEYWORDS.items():
                score = SequenceMatcher(None, fragment, kw).ratio()
                if score > 0.6 and score > best_score:
                    best_score = score
                    best_code = code
                    best_kw = kw

    if best_code and best_score >= 0.65:
        return best_code, best_kw, round(best_score, 2)

    return None, None, 0.0


def _match_province(text: str) -> Tuple[Optional[str], float]:
    """匹配所有省份，多个用逗号连接"""
    matched = []
    for kw, code in PROVINCE_KEYWORDS.items():
        if kw in text:
            matched.append(code)
    if len(matched) > 1:
        return ",".join(matched), 0.95
    elif len(matched) == 1:
        return matched[0], 0.95
    return None, 0.0


def _match_city(text: str) -> Tuple[Optional[str], float]:
    """匹配地市，返回 (city_code, confidence)"""
    for kw, code in CITY_KEYWORDS.items():
        if kw in text:
            return code, 0.95
    return None, 0.0


def _match_action(text: str) -> Tuple[str, float]:
    """匹配操作类型，返回 (action, confidence)"""
    action_rules = [
        (["同比", "去年同期", "同比增长", "同比增速"], "compare_yoy", 0.95),
        (["环比", "上月", "环比增长", "月环比"], "compare_mom", 0.90),
        (["排名", "排行", "前几名", "前几", "第几", "TOP"], "rank", 0.95),
        (["趋势", "变化趋势", "走势", "变动", "对比"], "trend", 0.90),
        (["占比", "构成", "比重", "比例", "分布"], "proportion", 0.85),
        (["汇总", "概览", "总体", "整体", "概况"], "summary", 0.80),
    ]
    for keywords, action, conf in action_rules:
        if any(kw in text for kw in keywords):
            return action, conf
    return "query", 0.5


def _match_time(text: str) -> Tuple[Optional[str], float]:
    """匹配时间，支持绝对时间和相对时间（含中文数字）"""
    now = datetime.now()

    # 中文数字映射
    CN_NUM = {"一": 1, "二": 2, "两": 2, "三": 3, "四": 4, "五": 5, "六": 6,
              "七": 7, "八": 8, "九": 9, "十": 10, "半": 6}

    # 相对时间
    for kw, offset in RELATIVE_TIME.items():
        if kw in text:
            y, m = now.year, now.month + offset
            while m <= 0:
                y -= 1
                m += 12
            return f"{y:04d}-{m:02d}", 0.90

    # 绝对时间：2024年5月 / 2024-05
    m = TIME_PATTERN.search(text)
    if m:
        year, month = m.group(1), m.group(2).zfill(2)
        return f"{year}-{month}", 0.95

    # 多个月份：近N个月（支持阿拉伯数字和中文数字）
    range_pattern = re.compile(r"近(\d+)个?月|最近(\d+)个?月")
    rm = range_pattern.search(text)
    if rm:
        n = int(rm.group(1) or rm.group(2))
    else:
        # 中文数字：近三个月、近半年
        cn_pattern = re.compile(r"近([一二两三四五六七八九十半])个?月")
        cm = cn_pattern.search(text)
        if cm:
            n = CN_NUM.get(cm.group(1), 3)
        else:
            n = 0

    if n > 0:
        periods = []
        for i in range(n):
            y, m = now.year, now.month - i
            while m <= 0:
                y -= 1
                m += 12
            periods.append(f"{y:04d}-{m:02d}")
        return ",".join(reversed(periods)), 0.85

    return None, 0.0


def _match_limit(text: str) -> Optional[int]:
    """提取排名限制数量"""
    m = re.search(r"前(\d+)|TOP\s*(\d+)|前几名", text, re.IGNORECASE)
    if m:
        return int(m.group(1) or m.group(2) or 10)
    return None


def _calc_confidence(scores: list) -> float:
    """加权计算综合置信度"""
    if not scores:
        return 0.0
    weights = [0.35, 0.25, 0.20, 0.20]  # indicator > time > province > action
    total = 0.0
    for i, s in enumerate(scores[:len(weights)]):
        w = weights[i] if i < len(weights) else 0.1
        total += s * w
    return round(total, 2)


def _keyword_parse(text: str) -> dict:
    """增强关键词匹配 + 模糊匹配兜底解析"""
    warnings = []

    # 指标匹配
    ind_code, ind_kw, ind_conf = _fuzzy_match_indicator(text)
    if not ind_code:
        warnings.append("未识别到明确指标，将使用默认指标")
        ind_code = None
    elif ind_conf < 0.8:
        warnings.append(f"指标'{ind_kw}'匹配置信度较低({ind_conf})")

    # 省份匹配
    prov_code, prov_conf = _match_province(text)

    # 城市匹配
    city_code, city_conf = _match_city(text)

    # 时间匹配
    time_period, time_conf = _match_time(text)

    # 操作类型
    action, action_conf = _match_action(text)

    # 排名限制
    limit = _match_limit(text)

    # 综合置信度
    confidence = _calc_confidence([ind_conf, time_conf, prov_conf, action_conf])

    # 构建友好的 answer_text
    if ind_kw:
        answer_text = f"正在查询：{ind_kw}"
        if prov_code:
            answer_text += f"（{text[text.index(ind_kw)-4:text.index(ind_kw)] if text.index(ind_kw)>4 else ''}）"
    else:
        answer_text = f"正在分析：{text[:50]}"

    return {
        "indicator_code": ind_code,
        "indicator_keyword": ind_kw,
        "time_period": time_period,
        "province_code": prov_code,
        "city_code": city_code,
        "action": action,
        "limit": limit,
        "answer_text": answer_text,
        "_confidence": confidence,
        "_warnings": warnings,
        "_source": "keyword",
    }


def parse_query(text: str, context_rounds: list = None) -> dict:
    """
    解析自然语言查询，返回结构化参数。

    三层策略：
    1. LLM 解析（最高精度，需 API Key）
    2. LLM 失败/无 Key → 增强关键词 + 模糊匹配
    3. 所有路径均标注置信度和警告信息

    返回 dict 包含：
    - indicator_code, time_period, province_code, city_code, action, limit
    - answer_text, _confidence, _warnings, _source
    """
    # 无 API Key 时直接走关键词路径
    if not settings.openai_api_key:
        result = _keyword_parse(text)
        # 融合上下文信息
        if context_rounds and not result.get("indicator_code"):
            for rd in reversed(context_rounds[-5:]):
                ctx_query = rd.get("query", "") if isinstance(rd, dict) else ""
                if ctx_query:
                    inherited = _fuzzy_match_indicator(ctx_query)
                    if inherited[0]:
                        result["indicator_code"] = inherited[0]
                        result["_warnings"].append("指标继承自上一轮对话")
                        result["_confidence"] = max(result["_confidence"], 0.6)
                        break
        return result

    try:
        client = OpenAI(
            api_key=settings.openai_api_key,
            base_url=settings.openai_base_url,
        )
        messages = [{"role": "system", "content": _build_system_prompt()}]

        # 加入历史上下文（最近5轮，包含向量检索命中的相关历史）
        if context_rounds:
            for round_data in context_rounds[-5:]:
                messages.append({
                    "role": "user",
                    "content": round_data.get("query", "")
                })
                messages.append({
                    "role": "assistant",
                    "content": round_data.get("result_summary", "")
                })

        messages.append({"role": "user", "content": text})

        resp = client.chat.completions.create(
            model=settings.openai_model,
            messages=messages,
            temperature=0,
            max_tokens=384,
            timeout=25,
            response_format={"type": "json_object"},
        )
        content = resp.choices[0].message.content
        parsed = json.loads(content)

        # LLM 返回结果标记高置信度
        parsed["_confidence"] = 0.90
        parsed["_warnings"] = []
        parsed["_source"] = "llm"

        # 如果 LLM 未识别到指标，用关键词匹配补充
        if not parsed.get("indicator_code"):
            ind_code, ind_kw, ind_conf = _fuzzy_match_indicator(text)
            if ind_code:
                parsed["indicator_code"] = ind_code
                parsed["_confidence"] = min(parsed["_confidence"], 0.70)
                parsed["_warnings"].append(f"LLM未识别指标，关键词匹配到'{ind_kw}'")

        return parsed

    except Exception as e:
        # LLM 失败，降级
        result = _keyword_parse(text)
        result["_warnings"].append(f"LLM解析失败({str(e)[:50]})，已降级到关键词匹配")
        return result
