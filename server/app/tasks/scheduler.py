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

    scheduler.add_job(
        daily_report_push_job,
        trigger="cron",
        hour=8,
        minute=0,
        id="daily_report_push",
        replace_existing=True,
        misfire_grace_time=600,
    )
    logger.info("[Scheduler] 定时任务注册完成：daily_report_push (每日 08:00)")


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


# ============================================================
# P1-3: 定时报告推送任务
# ============================================================

def daily_report_push_job():
    """
    每日检查启用了定时推送的报告模板，按 cron 表达式匹配后自动生成报告。
    每天早上 8:00 执行。
    """
    import logging
    logger = logging.getLogger(__name__)
    logger.info("[Scheduler] 定时报告推送任务开始")

    from ..database import SessionLocal
    from ..models.orm_models import ReportTemplate, ReportTask, ReportType, TaskStatus, User
    from ..services import report_service
    from datetime import datetime
    from croniter import croniter

    db = SessionLocal()
    success_count = 0
    fail_count = 0

    try:
        templates = db.query(ReportTemplate).filter(
            ReportTemplate.is_active == True,
            ReportTemplate.schedule_enabled == True,
        ).all()

        now = datetime.now()

        for tpl in templates:
            if not tpl.schedule_cron:
                continue
            try:
                # 检查当前时间是否匹配 cron 表达式
                cron = croniter(tpl.schedule_cron, now)
                prev = cron.get_prev(datetime)
                # 如果上一次触发时间在一小时以内，则执行
                if (now - prev).total_seconds() < 3600:
                    rt = tpl.report_type
                    if hasattr(rt, 'value'):
                        rt_val = rt.value
                    else:
                        rt_val = str(rt)
                    month_str = now.strftime("%Y-%m")
                    task = ReportTask(
                        month=month_str,
                        report_type=rt if isinstance(rt, ReportType) else ReportType(rt_val),
                        status=TaskStatus.pending,
                        created_by=tpl.created_by,
                        create_time=now,
                    )
                    db.add(task)
                    db.commit()
                    db.refresh(task)

                    # 执行报告生成
                    task.status = TaskStatus.running
                    db.commit()
                    owner = db.query(User).filter(User.id == tpl.created_by).first()
                    try:
                        if rt_val == "pdf":
                            file_path = report_service.generate_pdf_report(db, task, owner)
                        else:
                            file_path = report_service.generate_word_report(db, task, owner)
                        task.file_path = str(file_path)
                        task.status = TaskStatus.success
                        task.finish_time = datetime.utcnow()
                        db.commit()
                        success_count += 1
                        logger.info(f"[Scheduler] 模板 #{tpl.id} ({tpl.name}) 报告生成成功")
                    except Exception as e:
                        task.status = TaskStatus.failed
                        task.finish_time = datetime.utcnow()
                        db.commit()
                        fail_count += 1
                        logger.error(f"[Scheduler] 模板 #{tpl.id} ({tpl.name}) 报告生成失败: {e}")
            except Exception as e:
                logger.warning(f"[Scheduler] 模板 #{tpl.id} cron 解析失败: {e}")
                continue

    except Exception as e:
        logger.exception(f"[Scheduler] 定时报告推送任务异常: {e}")
    finally:
        db.close()

    logger.info(f"[Scheduler] 定时报告推送任务结束。成功: {success_count}, 失败: {fail_count}")
