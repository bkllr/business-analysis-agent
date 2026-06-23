"""
认证 API - POST /api/auth/login, POST /api/auth/refresh
"""
from datetime import datetime, timezone, timedelta
from fastapi import APIRouter, Depends, HTTPException, status
from sqlalchemy.orm import Session

from ..database import get_db
from ..models import User
from ..schemas import LoginRequest, LoginResponse, RefreshRequest, ApiResponse, UserInfo
from ..auth import (
    verify_password, create_access_token, create_refresh_token,
    decode_token, get_current_user
)
from ..config import get_settings

router = APIRouter(prefix="/api/auth", tags=["认证"])
settings = get_settings()


@router.post("/login")
def login(req: LoginRequest, db: Session = Depends(get_db)):
    """用户名+密码登录，返回 JWT"""
    user = db.query(User).filter(
        User.username == req.username,
        User.is_active == True
    ).first()

    if not user or not verify_password(req.password, user.hashed_password):
        raise HTTPException(
            status_code=status.HTTP_401_UNAUTHORIZED,
            detail="用户名或密码错误",
        )

    token_payload = {
        "user_id": user.id,
        "username": user.username,
        "role": user.role.value,
        "province_codes": user.province_codes or [],
        "city_codes": user.city_codes or [],
    }
    access_token = create_access_token(token_payload)
    refresh_token = create_refresh_token({"user_id": user.id})

    expires_at = (
        datetime.now(timezone.utc)
        + timedelta(minutes=settings.jwt_access_token_expire_minutes)
    ).isoformat()

    return ApiResponse.ok(LoginResponse(
        token=access_token,
        expires_at=expires_at,
        refresh_token=refresh_token,
        user=UserInfo(
            id=user.id,
            username=user.username,
            display_name=user.display_name,
            role=user.role.value,
            province_codes=user.province_codes or [],
            city_codes=user.city_codes or [],
            created_at=user.created_at.isoformat() if user.created_at else None,
        )
    ))


@router.post("/refresh")
def refresh_token(req: RefreshRequest, db: Session = Depends(get_db)):
    """使用 refresh_token 换取新的 access_token"""
    payload = decode_token(req.refresh_token)
    if not payload or payload.get("type") != "refresh":
        raise HTTPException(status_code=401, detail="Refresh token 无效或已过期")

    user_id = payload.get("user_id")
    user = db.query(User).filter(User.id == user_id, User.is_active == True).first()
    if not user:
        raise HTTPException(status_code=401, detail="用户不存在")

    token_payload = {
        "user_id": user.id,
        "username": user.username,
        "role": user.role.value,
        "province_codes": user.province_codes or [],
        "city_codes": user.city_codes or [],
    }
    access_token = create_access_token(token_payload)
    expires_at = (
        datetime.now(timezone.utc)
        + timedelta(minutes=settings.jwt_access_token_expire_minutes)
    ).isoformat()

    return ApiResponse.ok({"token": access_token, "expires_at": expires_at})


@router.get("/me")
def get_me(current_user: User = Depends(get_current_user)):
    """获取当前登录用户信息"""
    return ApiResponse.ok(UserInfo(
        id=current_user.id,
        username=current_user.username,
        display_name=current_user.display_name,
        role=current_user.role.value,
        province_codes=current_user.province_codes or [],
        city_codes=current_user.city_codes or [],
        created_at=current_user.created_at.isoformat() if current_user.created_at else None,
    ))
