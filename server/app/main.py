"""
FastAPI 应用入口

经营分析智能体服务端主程序，负责：
- 初始化 FastAPI 应用
- 注册中间件（CORS、审计日志）
- 注册业务路由
- 全局异常统一封装
- 启动时自动建表
"""
from fastapi import FastAPI, Request, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import JSONResponse

from .config import settings
from .middleware.audit_log import AuditLogMiddleware
from .routers import auth, query, analysis, indicators, ingestion, report, admin
from .tasks.scheduler import lifespan


# ============================================================
# FastAPI 应用实例
# ============================================================
app = FastAPI(
    title="经营分析智能体",
    version="1.0.0",
    description="经营分析智能体后端 API 服务",
    docs_url="/docs",
    redoc_url="/redoc",
    lifespan=lifespan,
)


# ============================================================
# 中间件注册
# ============================================================
# CORS：开发阶段允许所有来源
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# 审计日志中间件：记录所有写操作
app.add_middleware(AuditLogMiddleware)


# ============================================================
# 全局异常处理器
# ============================================================
@app.exception_handler(HTTPException)
async def http_exception_handler(request: Request, exc: HTTPException):
    """统一处理 FastAPI HTTPException"""
    return JSONResponse(
        status_code=exc.status_code,
        content={
            "code": exc.status_code,
            "message": exc.detail,
            "data": None,
        },
    )


import traceback

@app.exception_handler(Exception)
async def general_exception_handler(request: Request, exc: Exception):
    """统一处理未捕获的通用异常"""
    print(f"[ERROR] {exc}")
    traceback.print_exc()
    return JSONResponse(
        status_code=500,
        content={
            "code": 500,
            "message": "服务器内部错误",
            "data": None,
        },
    )


# ============================================================
# 路由注册
# ============================================================
app.include_router(auth.router)
app.include_router(query.router)
app.include_router(analysis.router)
app.include_router(indicators.router)
app.include_router(ingestion.router)
app.include_router(report.router)
app.include_router(admin.router)


# ============================================================
# 健康检查
# ============================================================
@app.get("/health", tags=["健康检查"])
async def health_check():
    """服务健康检查"""
    return {"code": 200, "message": "ok", "data": {"status": "healthy"}}
