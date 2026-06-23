"""
APScheduler 定时任务调度器

注册方式：通过 FastAPI lifespan 集成，在应用启动时启动调度器，
应用关闭时优雅停止。
"""
import logging
from contextlib import asynccontextmanager

from apscheduler.schedulers.asyncio import AsyncIOScheduler
from fastapi import FastAPI

logger = logging.getLogger(__name__)

# 全局调度器实例
scheduler = AsyncIOScheduler(timezone="Asia/Shanghai")


# ============================================================
# 定时任务定义
# ============================================================

def daily_ingestion_job():
    """
    每日凌晨 2:00 执行数据接入任务。
    一期框架：创建 DB Session，记录日志，实际数据同步逻辑后续补充。
    """
    from ..database import SessionLocal
    from ..models.orm_models import IngestionSource, SourceStatus

    db = SessionLocal()
    try:
        logger.info("[Scheduler] 每日数据接入任务开始执行")

        # TODO: 遍历活跃的 IngestionSource，执行数据同步
        active_sources = (
            db.query(IngestionSource)
            .filter(IngestionSource.status == SourceStatus.active)
            .all()
        )
        logger.info(
            f"[Scheduler] 发现 {len(active_sources)} 个活跃数据源，"
            "等待后续同步逻辑实现"
        )

    except Exception as exc:
        logger.exception(f"[Scheduler] 每日数据接入任务执行异常：{exc}")
    finally:
        db.close()
        logger.info("[Scheduler] 每日数据接入任务执行完毕")


# ============================================================
# 调度器注册
# ============================================================

def setup_scheduler():
    """注册所有定时任务"""
    scheduler.add_job(
        daily_ingestion_job,
        trigger="cron",
        hour=2,
        minute=0,
        id="daily_ingestion",
        replace_existing=True,
        misfire_grace_time=300,   # 允许最多 5 分钟迟发
    )
    logger.info("[Scheduler] 定时任务注册完成：daily_ingestion (每日 02:00)")


# ============================================================
# FastAPI lifespan 上下文管理器
# ============================================================

@asynccontextmanager
async def lifespan(app: FastAPI):
    """
    FastAPI lifespan 管理器：
    - startup：自动建表、启动调度器
    - shutdown：优雅停止调度器
    """
    from ..database import engine, Base

    # 启动阶段
    logger.info("[Startup] 初始化数据库表结构")
    Base.metadata.create_all(bind=engine)

    logger.info("[Startup] 启动 APScheduler 调度器")
    setup_scheduler()
    scheduler.start()

    yield  # 应用运行中

    # 关闭阶段
    logger.info("[Shutdown] 停止 APScheduler 调度器")
    scheduler.shutdown(wait=False)
