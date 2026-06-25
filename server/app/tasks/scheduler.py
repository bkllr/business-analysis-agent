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

    遍历所有活跃数据源：
    - 已配置 sync_config  → 执行真实同步（连接源端 → 校验 → 入库）
    - 未配置 sync_config  → 跳过并记录警告日志
    - 同步失败             → 标记源状态为 error，记录异常日志
    """
    from ..database import SessionLocal
    from ..models.orm_models import IngestionSource, SourceStatus
    from ..services.data_sync import run_sync_for_source

    db = SessionLocal()
    try:
        logger.info("[Scheduler] 每日数据接入任务开始执行")

        active_sources = (
            db.query(IngestionSource)
            .filter(IngestionSource.status == SourceStatus.active)
            .all()
        )

        if not active_sources:
            logger.info("[Scheduler] 无活跃数据源，跳过同步")
            return

        logger.info(
            f"[Scheduler] 发现 {len(active_sources)} 个活跃数据源，开始逐个同步"
        )

        success_count = 0
        fail_count = 0
        skip_count = 0

        for source in active_sources:
            # 未配置 sync_config 的数据源跳过（兼容旧数据）
            if not source.sync_config or not source.sync_config.get("source_table"):
                logger.warning(
                    f"[Scheduler] 数据源 #{source.id} ({source.name}) "
                    "未配置 sync_config，跳过。请在数据接入页面配置源表名和列映射。"
                )
                skip_count += 1
                continue

            try:
                task_log = run_sync_for_source(source, db)
                status_val = (
                    task_log.status.value
                    if hasattr(task_log.status, "value")
                    else task_log.status
                )

                if status_val == "success":
                    success_count += 1
                    logger.info(
                        f"[Scheduler] 数据源 #{source.id} ({source.name}) "
                        f"同步成功，入库 {task_log.record_count} 条"
                    )
                else:
                    fail_count += 1
                    logger.error(
                        f"[Scheduler] 数据源 #{source.id} ({source.name}) "
                        f"同步失败: {task_log.error_msg}"
                    )

            except Exception as exc:
                fail_count += 1
                logger.exception(
                    f"[Scheduler] 数据源 #{source.id} ({source.name}) "
                    f"同步异常: {exc}"
                )

        logger.info(
            f"[Scheduler] 每日数据接入任务执行完毕。"
            f"成功: {success_count}, 失败: {fail_count}, 跳过: {skip_count}"
        )

    except Exception as exc:
        logger.exception(f"[Scheduler] 每日数据接入任务执行异常：{exc}")
    finally:
        db.close()
        logger.info("[Scheduler] 每日数据接入任务结束")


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
