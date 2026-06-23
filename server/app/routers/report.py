"""
报告生成 API - POST /api/report/generate
                GET  /api/report/tasks
                GET  /api/report/tasks/{id}/download
"""
import logging
from datetime import datetime
from typing import Optional

from fastapi import APIRouter, Depends, HTTPException, status, Query
from fastapi.responses import FileResponse
from sqlalchemy.orm import Session

from ..database import get_db
from ..auth import get_current_user
from ..models.orm_models import (
    ReportTask, User, TaskStatus, ReportType, UserRole
)
from ..schemas import (
    GenerateReportRequest, ReportTaskSchema, ApiResponse
)
from ..services import report_service

logger = logging.getLogger(__name__)

router = APIRouter(prefix="/api/report", tags=["报告生成"])


# ============================================================
# GET /api/report/available-months — 可生成报告的月份列表
# ============================================================
@router.get("/available-months")
def available_months(
    db: Session = Depends(get_db),
    _current_user: User = Depends(get_current_user),
):
    """返回宽表中有数据的月份列表，用于前端月份下拉"""
    from ..models.orm_models import IndicatorWideTable
    from sqlalchemy import func

    rows = (
        db.query(func.distinct(IndicatorWideTable.stat_period))
        .order_by(IndicatorWideTable.stat_period.desc())
        .all()
    )
    months = [r[0] for r in rows if r[0]]
    return ApiResponse.ok({"months": months})


# ============================================================
# POST /api/report/generate — 生成报告
# ============================================================
@router.post("/generate")
def generate_report(
    req: GenerateReportRequest,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """
    同步生成报告。
    - 创建 ReportTask（status=pending）
    - 调用 report_service 生成文件
    - 更新 status=completed / failed
    """
    # 校验报告类型
    try:
        report_type = ReportType(req.type)
    except ValueError:
        raise HTTPException(
            status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
            detail=f"不支持的报告类型：{req.type}，请使用 word 或 pdf",
        )

    # 创建任务记录
    task = ReportTask(
        month=req.month,
        report_type=report_type,
        status=TaskStatus.pending,
        created_by=current_user.id,
        create_time=datetime.utcnow(),
    )
    db.add(task)
    db.commit()
    db.refresh(task)

    # 同步调用生成服务
    try:
        task.status = TaskStatus.running
        db.commit()

        if report_type == ReportType.word:
            file_path = report_service.generate_word_report(db, task, current_user)
        else:
            file_path = report_service.generate_pdf_report(db, task, current_user)

        task.file_path = str(file_path)
        task.status = TaskStatus.success
        task.finish_time = datetime.utcnow()
        db.commit()
        db.refresh(task)

    except Exception as exc:
        logger.exception(f"[Report] 报告生成失败 task_id={task.id}: {exc}")
        task.status = TaskStatus.failed
        task.finish_time = datetime.utcnow()
        db.commit()
        db.refresh(task)
        raise HTTPException(
            status_code=status.HTTP_500_INTERNAL_SERVER_ERROR,
            detail=f"报告生成失败：{str(exc)}",
        )

    return ApiResponse.ok(
        _to_schema(task),
        message="报告生成成功",
    )


# ============================================================
# GET /api/report/tasks — 报告任务列表
# ============================================================
@router.get("/tasks")
def list_report_tasks(
    limit: int = Query(default=20, ge=1, le=100),
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """
    获取报告任务列表（按创建时间倒序）。
    集团管理员/平台管理员可见全部；省公司用户只能看到自己创建的任务。
    """
    query = db.query(ReportTask)

    if current_user.role not in (UserRole.group_admin, UserRole.platform_admin):
        # 普通用户只看自己的报告
        query = query.filter(ReportTask.created_by == current_user.id)

    tasks = (
        query
        .order_by(ReportTask.create_time.desc())
        .limit(limit)
        .all()
    )

    return ApiResponse.ok({"items": [_to_schema(t) for t in tasks]})


# ============================================================
# GET /api/report/tasks/{id}/download — 下载报告
# ============================================================
@router.get("/tasks/{task_id}/download")
def download_report(
    task_id: int,
    db: Session = Depends(get_db),
    current_user: User = Depends(get_current_user),
):
    """
    下载报告文件。
    - 检查任务存在
    - 检查用户权限
    - 检查文件存在
    - 返回 FileResponse
    """
    import os

    task = db.query(ReportTask).filter(ReportTask.id == task_id).first()
    if not task:
        raise HTTPException(
            status_code=status.HTTP_404_NOT_FOUND,
            detail="报告任务不存在",
        )

    # 权限校验
    if current_user.role not in (UserRole.group_admin, UserRole.platform_admin):
        if task.created_by != current_user.id:
            raise HTTPException(
                status_code=status.HTTP_403_FORBIDDEN,
                detail="无权下载该报告",
            )

    if task.status != TaskStatus.success:
        raise HTTPException(
            status_code=status.HTTP_409_CONFLICT,
            detail=f"报告尚未生成完成，当前状态：{task.status.value}",
        )

    if not task.file_path or not os.path.isfile(task.file_path):
        raise HTTPException(
            status_code=status.HTTP_404_NOT_FOUND,
            detail="报告文件不存在或已被清理",
        )

    ext = "docx" if task.report_type == ReportType.word else "pdf"
    filename = f"经营分析月报_{task.month}.{ext}"

    return FileResponse(
        path=task.file_path,
        media_type=(
            "application/vnd.openxmlformats-officedocument.wordprocessingml.document"
            if ext == "docx" else "application/pdf"
        ),
        filename=filename,
    )


# ============================================================
# 内部辅助
# ============================================================
def _to_schema(task: ReportTask) -> ReportTaskSchema:
    type_label = "Word" if task.report_type == ReportType.word else "PDF"
    title = f"经营分析月报 {task.month} {type_label}"
    status_map = {
        "pending": "待处理",
        "running": "生成中",
        "success": "已完成",
        "failed":  "失败",
    }
    return ReportTaskSchema(
        id=task.id,
        title=title,
        month=task.month,
        type=task.report_type.value,
        status=task.status.value,
        status_display=status_map.get(task.status.value, task.status.value),
        file_path=task.file_path or "",
        create_time=task.create_time,
        finish_time=task.finish_time,
    )
