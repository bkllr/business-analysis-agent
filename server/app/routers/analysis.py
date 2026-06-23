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
from ..models import User, IndicatorWideTable, IndicatorDef, IndicatorCategory
from ..schemas import (
    ApiResponse, AnalyzeRequest, AnalysisItem, AnalysisResponse,
    ChartData, ChartSeries, ChartAnnotation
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


def _calc_change_rate(current: float, previous: float) -> Optional[float]:
    """计算变化率，previous 为 0 时返回 None"""
    if previous is None or previous == 0:
        return None
    return round((current - previous) / previous * 100, 2)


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
