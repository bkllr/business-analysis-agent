"""
指标管理 API - /api/indicators/*
提供指标定义与分类的 CRUD 能力。
"""
from typing import List, Optional
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.orm import Session

from ..database import get_db
from ..models import User, UserRole, IndicatorDef, IndicatorCategory, IndicatorLineage, IndicatorVersion
from ..schemas import (
    ApiResponse, IndicatorDefSchema, IndicatorCategorySchema,
    IndicatorCreateRequest, IndicatorUpdateRequest,
    LineageRelation, LineageGraph, IndicatorVersionItem
)
from ..auth import get_current_user

router = APIRouter(prefix="/api/indicators", tags=["指标管理"])


def require_indicator_admin(current_user: User = Depends(get_current_user)) -> User:
    """仅指标管理员或平台管理员可操作指标"""
    if current_user.role not in [UserRole.indicator_admin, UserRole.platform_admin]:
        raise HTTPException(status_code=403, detail="无权操作指标")
    return current_user


@router.get("")
def list_indicators(
    category: Optional[str] = Query(None, description="分类 code 过滤"),
    search: Optional[str] = Query(None, description="指标名称模糊搜索"),
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """获取指标列表，支持分类过滤和名称模糊搜索"""
    query = db.query(IndicatorDef).filter(IndicatorDef.is_active == True)
    if category:
        query = query.filter(IndicatorDef.category_code == category)
    if search:
        query = query.filter(IndicatorDef.name.contains(search))
    indicators = query.order_by(IndicatorDef.code).all()
    items = [IndicatorDefSchema.from_orm(ind) for ind in indicators]
    return ApiResponse.ok(data={"items": items, "total": len(items)})


@router.get("/categories")
def list_categories(
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """获取指标分类树（含父子层级关系）"""
    categories = db.query(IndicatorCategory).order_by(
        IndicatorCategory.level, IndicatorCategory.sort_order, IndicatorCategory.code
    ).all()
    items = [IndicatorCategorySchema.from_orm(cat) for cat in categories]
    return ApiResponse.ok(
        data={"items": items, "total": len(items)}
    )


# ============================================================
# IM-05: 数据资产目录（必须在 /{code} 之前注册，否则被路径参数拦截）
# ============================================================
@router.get("/catalog")
def get_asset_catalog(
    search: Optional[str] = Query(None, description="关键词搜索（指标名称/分类名称/来源）"),
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """
    获取数据资产目录：按主题域展示指标数据、业务主题数据及分析数据集。
    返回按分类分组的指标列表，含记录数、最新数据周期等元信息。
    """
    from ..models.orm_models import IndicatorWideTable

    # 查询所有活跃指标
    ind_query = db.query(IndicatorDef).filter(IndicatorDef.is_active == True)
    if search:
        keyword = f"%{search}%"
        ind_query = ind_query.filter(
            IndicatorDef.name.ilike(keyword) |
            IndicatorDef.code.ilike(keyword) |
            IndicatorDef.source_desc.ilike(keyword)
        )
    indicators = ind_query.order_by(IndicatorDef.code).all()

    # 查询所有分类
    categories = db.query(IndicatorCategory).order_by(
        IndicatorCategory.level, IndicatorCategory.sort_order
    ).all()
    cat_map = {c.code: {"code": c.code, "name": c.name, "level": c.level} for c in categories}

    # 批量查询每个指标在宽表中的元信息
    ind_codes = [ind.code for ind in indicators]
    meta_map = {}  # code -> {"record_count": N, "latest_period": "YYYY-MM"}
    if ind_codes:
        from sqlalchemy import func as sqlfunc
        meta_rows = db.query(
            IndicatorWideTable.indicator_code,
            sqlfunc.count(IndicatorWideTable.id).label("cnt"),
            sqlfunc.max(IndicatorWideTable.stat_period).label("latest"),
        ).filter(
            IndicatorWideTable.indicator_code.in_(ind_codes)
        ).group_by(
            IndicatorWideTable.indicator_code
        ).all()
        for row in meta_rows:
            meta_map[row.indicator_code] = {
                "record_count": row.cnt,
                "latest_period": row.latest or "",
            }

    # 按分类分组
    grouped = {}  # category_code -> {"category": {...}, "indicators": [...]}
    for ind in indicators:
        cat_code = ind.category_code or "__uncategorized__"
        if cat_code not in grouped:
            cat_info = cat_map.get(cat_code, {"code": cat_code, "name": "未分类", "level": 0})
            grouped[cat_code] = {
                "category_code": cat_info["code"],
                "category_name": cat_info["name"],
                "indicators": [],
            }

        meta = meta_map.get(ind.code, {})
        record_count = meta.get("record_count", 0)
        latest_period = meta.get("latest_period", "")

        # 数据状态判断
        data_status = "暂无数据"
        if record_count > 0 and latest_period:
            from datetime import datetime as dt
            try:
                latest_ym = dt.strptime(latest_period, "%Y-%m")
                now = dt.now()
                current_ym = dt(now.year, now.month, 1)
                if latest_ym >= current_ym:
                    data_status = "最新"
                else:
                    diff_months = (current_ym.year - latest_ym.year) * 12 + (current_ym.month - latest_ym.month)
                    if diff_months == 1:
                        data_status = "T+1"
                    else:
                        data_status = f"数据截至{latest_period}"
            except ValueError:
                data_status = "最新" if record_count > 0 else "暂无数据"

        grouped[cat_code]["indicators"].append({
            "code": ind.code,
            "name": ind.name,
            "unit": ind.unit or "",
            "source_desc": ind.source_desc or "",
            "calc_expression": ind.calc_expression or "",
            "record_count": record_count,
            "latest_period": latest_period,
            "data_status": data_status,
        })

    # 按分类排序（先按level再按名称）
    catalog = sorted(grouped.values(), key=lambda g: (
        cat_map.get(g["category_code"], {}).get("level", 99),
        g["category_name"]
    ))

    total_indicators = sum(len(g["indicators"]) for g in catalog)

    return ApiResponse.ok(data={
        "catalog": catalog,
        "total_categories": len(catalog),
        "total_indicators": total_indicators,
    })


@router.get("/{code}")
def get_indicator(
    code: str,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """获取单个指标详情"""
    indicator = db.query(IndicatorDef).filter(
        IndicatorDef.code == code,
        IndicatorDef.is_active == True,
    ).first()
    if not indicator:
        raise HTTPException(status_code=404, detail="指标不存在")
    return ApiResponse.ok(data=IndicatorDefSchema.from_orm(indicator))


@router.post("")
def create_indicator(
    req: IndicatorCreateRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(require_indicator_admin),
):
    """新增指标（仅指标管理员/平台管理员）"""
    existing = db.query(IndicatorDef).filter(IndicatorDef.code == req.code).first()
    if existing:
        raise HTTPException(status_code=400, detail="指标 code 已存在")

    # 校验分类存在性
    if req.category_code:
        category = db.query(IndicatorCategory).filter(
            IndicatorCategory.code == req.category_code
        ).first()
        if not category:
            raise HTTPException(status_code=400, detail="指标分类不存在")

    indicator = IndicatorDef(
        code=req.code,
        name=req.name,
        unit=req.unit,
        category_code=req.category_code or None,
        source_desc=req.source_desc,
        calc_expression=req.calc_expression,
        is_active=True,
    )
    db.add(indicator)
    db.commit()
    db.refresh(indicator)
    return ApiResponse.ok(data=IndicatorDefSchema.from_orm(indicator))


@router.put("/{code}")
def update_indicator(
    code: str,
    req: IndicatorUpdateRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(require_indicator_admin),
):
    """更新指标（仅指标管理员/平台管理员）"""
    indicator = db.query(IndicatorDef).filter(
        IndicatorDef.code == code,
        IndicatorDef.is_active == True,
    ).first()
    if not indicator:
        raise HTTPException(status_code=404, detail="指标不存在")

    # 校验分类存在性
    if req.category_code is not None:
        category = db.query(IndicatorCategory).filter(
            IndicatorCategory.code == req.category_code
        ).first()
        if not category:
            raise HTTPException(status_code=400, detail="指标分类不存在")
        indicator.category_code = req.category_code

    if req.name is not None:
        indicator.name = req.name
    if req.unit is not None:
        indicator.unit = req.unit
    if req.source_desc is not None:
        indicator.source_desc = req.source_desc
    if req.calc_expression is not None:
        indicator.calc_expression = req.calc_expression

    db.commit()
    db.refresh(indicator)
    return ApiResponse.ok(data=IndicatorDefSchema.from_orm(indicator))


# ============================================================
# P1-4: 指标血缘管理
# ============================================================
@router.get("/{code}/lineage")
def get_indicator_lineage(
    code: str,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """获取指标血缘关系图"""
    ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
    if not ind:
        raise HTTPException(status_code=404, detail="指标不存在")

    upstream = db.query(IndicatorLineage).filter(
        IndicatorLineage.downstream_code == code
    ).all()
    downstream = db.query(IndicatorLineage).filter(
        IndicatorLineage.upstream_code == code
    ).all()

    return ApiResponse.ok(LineageGraph(
        indicator_code=code,
        indicator_name=ind.name,
        upstream=[LineageRelation(
            id=r.id, upstream_code=r.upstream_code,
            downstream_code=r.downstream_code,
            relation_type=r.relation_type or "derived",
            description=r.description or "",
        ) for r in upstream],
        downstream=[LineageRelation(
            id=r.id, upstream_code=r.upstream_code,
            downstream_code=r.downstream_code,
            relation_type=r.relation_type or "derived",
            description=r.description or "",
        ) for r in downstream],
    ))


@router.post("/{code}/lineage")
def add_lineage_relation(
    code: str,
    upstream_code: str = Query(..., description="上游指标编码"),
    relation_type: str = Query("derived"),
    description: str = Query(""),
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
    _: User = Depends(require_indicator_admin),
):
    """添加指标血缘关系"""
    ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
    upstream = db.query(IndicatorDef).filter(IndicatorDef.code == upstream_code).first()
    if not ind or not upstream:
        raise HTTPException(status_code=404, detail="指标不存在")

    existing = db.query(IndicatorLineage).filter(
        IndicatorLineage.upstream_code == upstream_code,
        IndicatorLineage.downstream_code == code,
    ).first()
    if existing:
        raise HTTPException(status_code=409, detail="该血缘关系已存在")

    rel = IndicatorLineage(
        upstream_code=upstream_code,
        downstream_code=code,
        relation_type=relation_type,
        description=description,
    )
    db.add(rel)
    db.commit()
    db.refresh(rel)
    return ApiResponse.ok(LineageRelation(
        id=rel.id, upstream_code=rel.upstream_code,
        downstream_code=rel.downstream_code,
        relation_type=rel.relation_type,
        description=rel.description or "",
    ), message="血缘关系添加成功")


@router.delete("/{code}/lineage/{relation_id}")
def delete_lineage_relation(
    code: str,
    relation_id: int,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
    _: User = Depends(require_indicator_admin),
):
    """删除指标血缘关系"""
    rel = db.query(IndicatorLineage).filter(IndicatorLineage.id == relation_id).first()
    if not rel:
        raise HTTPException(status_code=404, detail="血缘关系不存在")
    db.delete(rel)
    db.commit()
    return ApiResponse.ok(None, message="血缘关系已删除")


# ============================================================
# P1-4: 指标版本追溯
# ============================================================
@router.get("/{code}/versions")
def get_indicator_versions(
    code: str,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """获取指标版本历史"""
    ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
    if not ind:
        raise HTTPException(status_code=404, detail="指标不存在")

    versions = db.query(IndicatorVersion).filter(
        IndicatorVersion.indicator_code == code
    ).order_by(IndicatorVersion.version.desc()).all()

    if not versions:
        # 当前作为初始版本返回
        return ApiResponse.ok([IndicatorVersionItem(
            id=0, indicator_code=code, version=1,
            name=ind.name, unit=ind.unit or "", formula=ind.calc_expression or "",
            change_reason="初始版本", snapshot=None, created_at=ind.created_at,
        )])

    return ApiResponse.ok([IndicatorVersionItem(
        id=v.id, indicator_code=v.indicator_code, version=v.version,
        name=v.name, unit=v.unit or "", formula=v.calc_expression or "",
        changed_by=v.changed_by, change_reason=v.change_reason or "",
        snapshot=v.snapshot, created_at=v.created_at,
    ) for v in versions])


@router.post("/{code}/versions")
def create_indicator_version(
    code: str,
    change_reason: str = Query(..., description="变更原因"),
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
    _: User = Depends(require_indicator_admin),
):
    """为指标创建新版本快照"""
    ind = db.query(IndicatorDef).filter(IndicatorDef.code == code).first()
    if not ind:
        raise HTTPException(status_code=404, detail="指标不存在")

    # 获取当前最大版本号
    max_v = db.query(IndicatorVersion).filter(
        IndicatorVersion.indicator_code == code
    ).order_by(IndicatorVersion.version.desc()).first()
    next_v = (max_v.version + 1) if max_v else 1

    ver = IndicatorVersion(
        indicator_code=code,
        version=next_v,
        name=ind.name,
        unit=ind.unit or "",
        formula=ind.calc_expression or "",
        changed_by=current_user.id,
        change_reason=change_reason,
        snapshot={
            "name": ind.name, "unit": ind.unit,
            "formula": ind.calc_expression, "category_code": ind.category_code,
            "is_active": ind.is_active,
        },
    )
    db.add(ver)
    db.commit()
    db.refresh(ver)
    return ApiResponse.ok(IndicatorVersionItem(
        id=ver.id, indicator_code=ver.indicator_code,
        version=ver.version, name=ver.name,
        unit=ver.unit or "", formula=ver.calc_expression or "",
        changed_by=ver.changed_by, change_reason=ver.change_reason or "",
        snapshot=ver.snapshot, created_at=ver.created_at,
    ), message=f"版本 v{next_v} 创建成功")
