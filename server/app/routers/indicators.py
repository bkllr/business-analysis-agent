"""
指标管理 API - /api/indicators/*
提供指标定义与分类的 CRUD 能力。
"""
from typing import List, Optional
from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.orm import Session

from ..database import get_db
from ..models import User, UserRole, IndicatorDef, IndicatorCategory
from ..schemas import (
    ApiResponse, IndicatorDefSchema, IndicatorCategorySchema,
    IndicatorCreateRequest, IndicatorUpdateRequest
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
