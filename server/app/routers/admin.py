"""
系统管理 API - 用户管理、审计日志、任务状态
"""
from datetime import datetime, timedelta
from typing import Optional, List

from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.orm import Session

from ..database import get_db
from ..models import User, UserRole, AuditLog, IngestionTaskLog, IngestionSource, TaskStatus
from ..schemas import (
    ApiResponse, UserSchema, UpdateUserRoleRequest, UpdateUserGeoRequest,
    AuditLogSchema, TaskStatusItem, TaskStatusResponse,
)
from ..auth import get_current_user


router = APIRouter(prefix="/api/admin", tags=["系统管理"])


# ============================================================
# 权限辅助
# ============================================================
def require_platform_admin(current_user: User = Depends(get_current_user)) -> User:
    if current_user.role != UserRole.platform_admin:
        raise HTTPException(status_code=403, detail="仅平台管理员可操作")
    return current_user


def require_admin_or_ops(current_user: User = Depends(get_current_user)) -> User:
    if current_user.role not in [UserRole.platform_admin, UserRole.ops_admin]:
        raise HTTPException(status_code=403, detail="无权访问")
    return current_user


# ============================================================
# 用户管理
# ============================================================
@router.get("/users")
def list_users(
    role: Optional[str] = Query(None, description="按角色过滤"),
    search: Optional[str] = Query(None, description="用户名模糊搜索"),
    _current_user: User = Depends(require_platform_admin),
    db: Session = Depends(get_db),
):
    """获取用户列表（platform_admin），脱敏不返回密码"""
    query = db.query(User)
    if role:
        try:
            role_enum = UserRole(role)
        except ValueError:
            raise HTTPException(status_code=400, detail=f"无效的角色: {role}")
        query = query.filter(User.role == role_enum)
    if search:
        query = query.filter(User.username.ilike(f"%{search}%"))

    users = query.order_by(User.id).all()
    items = [UserSchema.model_validate(u) for u in users]
    return ApiResponse.ok({"items": items, "total": len(items)})


@router.put("/users/{user_id}/role")
def update_user_role(
    user_id: int,
    body: UpdateUserRoleRequest,
    _current_user: User = Depends(require_platform_admin),
    db: Session = Depends(get_db),
):
    """修改用户角色（platform_admin）"""
    user = db.query(User).filter(User.id == user_id).first()
    if not user:
        raise HTTPException(status_code=404, detail="用户不存在")

    try:
        new_role = UserRole(body.role)
    except ValueError:
        raise HTTPException(status_code=400, detail=f"无效的角色: {body.role}")

    user.role = new_role
    db.commit()
    db.refresh(user)
    return ApiResponse.ok(UserSchema.model_validate(user))


@router.put("/users/{user_id}/geo")
def update_user_geo(
    user_id: int,
    body: UpdateUserGeoRequest,
    _current_user: User = Depends(require_platform_admin),
    db: Session = Depends(get_db),
):
    """修改用户地理权限（platform_admin）"""
    user = db.query(User).filter(User.id == user_id).first()
    if not user:
        raise HTTPException(status_code=404, detail="用户不存在")

    user.province_codes = body.province_codes
    user.city_codes = body.city_codes
    db.commit()
    db.refresh(user)
    return ApiResponse.ok(UserSchema.model_validate(user))


# ============================================================
# 审计日志
# ============================================================
@router.get("/audit-logs")
def list_audit_logs(
    start_date: Optional[str] = Query(None, description="起始日期 YYYY-MM-DD"),
    end_date: Optional[str] = Query(None, description="结束日期 YYYY-MM-DD"),
    user_id: Optional[int] = Query(None, description="按用户ID过滤"),
    limit: int = Query(100, ge=1, le=500, description="返回条数"),
    _current_user: User = Depends(require_admin_or_ops),
    db: Session = Depends(get_db),
):
    """获取审计日志列表（platform_admin / ops_admin）"""
    query = db.query(AuditLog)

    if start_date:
        try:
            sd = datetime.strptime(start_date, "%Y-%m-%d")
            query = query.filter(AuditLog.timestamp >= sd)
        except ValueError:
            raise HTTPException(status_code=400, detail="start_date 格式错误，应为 YYYY-MM-DD")

    if end_date:
        try:
            ed = datetime.strptime(end_date, "%Y-%m-%d")
            # 包含当天，加一天做上限
            query = query.filter(AuditLog.timestamp < ed + timedelta(days=1))
        except ValueError:
            raise HTTPException(status_code=400, detail="end_date 格式错误，应为 YYYY-MM-DD")

    if user_id is not None:
        query = query.filter(AuditLog.user_id == user_id)

    logs = query.order_by(AuditLog.timestamp.desc()).limit(limit).all()
    items = [AuditLogSchema.model_validate(log) for log in logs]
    return ApiResponse.ok({"items": items, "total": len(items)})


# ============================================================
# 任务状态概览
# ============================================================
@router.get("/tasks/status")
def task_status_overview(
    _current_user: User = Depends(require_admin_or_ops),
    db: Session = Depends(get_db),
):
    """获取任务状态概览（platform_admin / ops_admin）"""
    # 查询所有数据源
    sources = db.query(IngestionSource).all()
    tasks: List[TaskStatusItem] = []

    for source in sources:
        # 取该数据源最近一条任务日志
        latest_log = (
            db.query(IngestionTaskLog)
            .filter(IngestionTaskLog.source_id == source.id)
            .order_by(IngestionTaskLog.start_time.desc())
            .first()
        )

        status_str = "unknown"
        last_run = ""
        if latest_log:
            status_str = latest_log.status.value if hasattr(latest_log.status, "value") else str(latest_log.status)
            last_run = latest_log.start_time.isoformat() if latest_log.start_time else ""

        tasks.append(TaskStatusItem(
            name=source.name,
            status=status_str,
            last_run=last_run,
            description=f"数据源类型: {source.db_type.value if hasattr(source.db_type, 'value') else source.db_type}",
        ))

    return ApiResponse.ok(TaskStatusResponse(tasks=tasks))
