"""
审计日志中间件 - 记录所有写操作（POST/PUT/DELETE）
"""
import json
import time
from datetime import datetime
from starlette.middleware.base import BaseHTTPMiddleware
from starlette.requests import Request
from starlette.responses import Response
from sqlalchemy.orm import Session

from ..database import SessionLocal
from ..models import AuditLog
from ..auth.jwt_utils import decode_token


# 不记录的路径
SKIP_PATHS = {"/docs", "/openapi.json", "/redoc", "/health"}
# 只记录写操作
AUDIT_METHODS = {"POST", "PUT", "DELETE", "PATCH"}


class AuditLogMiddleware(BaseHTTPMiddleware):
    async def dispatch(self, request: Request, call_next) -> Response:
        # 快速跳过不需要审计的请求
        if (request.method not in AUDIT_METHODS
                or request.url.path in SKIP_PATHS
                or request.url.path.startswith("/docs")):
            return await call_next(request)

        start_time = time.time()
        response = await call_next(request)

        # 异步写入审计日志（不阻塞响应）
        try:
            self._write_audit_log(request, response.status_code)
        except Exception:
            pass  # 审计日志写入失败不影响主流程

        return response

    def _write_audit_log(self, request: Request, status_code: int):
        """解析 JWT 获取用户信息，写入审计日志"""
        user_id = None
        username = "anonymous"

        auth_header = request.headers.get("Authorization", "")
        if auth_header.startswith("Bearer "):
            token = auth_header[7:]
            payload = decode_token(token)
            if payload:
                user_id = payload.get("user_id")
                username = payload.get("username", "unknown")

        action = f"{request.method} {request.url.path}"
        ip_addr = (
            request.headers.get("X-Forwarded-For", "").split(",")[0].strip()
            or request.client.host if request.client else ""
        )

        db: Session = SessionLocal()
        try:
            log = AuditLog(
                user_id=user_id,
                username=username,
                action=action,
                target=str(request.url),
                detail=f"status={status_code}",
                ip_addr=ip_addr,
                timestamp=datetime.utcnow(),
            )
            db.add(log)
            db.commit()
        except Exception:
            db.rollback()
        finally:
            db.close()
