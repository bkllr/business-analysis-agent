"""
数据同步编排服务

职责：串联"连接源端 → 提取数据 → 质量校验 → 入库 → 记录日志"全流程。
被 trigger_sync 端点和 daily_ingestion_job 调度任务共同调用。
"""
import logging
from datetime import datetime
from typing import List, Dict, Any

from sqlalchemy import create_engine as sa_create_engine, text as sa_text
from sqlalchemy.orm import Session

from ..models.orm_models import (
    IngestionSource, IngestionTaskLog, IndicatorWideTable,
    TaskStatus, SourceStatus,
)
from .quality_validator import run_quality_checks

logger = logging.getLogger(__name__)


# ============================================================
# 辅助函数：构建连接 URL
# ============================================================

def _build_source_connection_url(source: IngestionSource) -> str:
    """根据 IngestionSource 配置构建 SQLAlchemy 连接 URL"""
    driver_map = {
        "mysql": "mysql+pymysql",
        "oracle": "oracle+cx_oracle",
        "pg": "postgresql+psycopg2",
    }
    db_type = (
        source.db_type.value
        if hasattr(source.db_type, "value")
        else source.db_type
    )
    driver = driver_map.get(db_type, "mysql+pymysql")
    # 支持空密码连接
    if source.password:
        return (
            f"{driver}://{source.username}:{source.password}"
            f"@{source.host}:{source.port}/{source.database_name}"
        )
    else:
        return (
            f"{driver}://{source.username}"
            f"@{source.host}:{source.port}/{source.database_name}"
        )


# ============================================================
# 辅助函数：从源端获取数据
# ============================================================

def _fetch_from_source(source: IngestionSource) -> List[Dict[str, Any]]:
    """
    从源数据库查询数据，并按 sync_config.column_mapping 映射为标准字段。

    sync_config 示例：
    {
        "source_table": "indicator_monthly_data",
        "column_mapping": {
            "kpi_code": "indicator_code",
            "month": "stat_period",
            "prov": "province_code",
            "city": "city_code",
            "val": "value"
        },
        "query_filter": "stat_period >= '2024-01'"
    }
    """
    config = source.sync_config or {}
    source_table = config.get("source_table", "")
    column_mapping = config.get("column_mapping", {})
    query_filter = config.get("query_filter", "")

    if not source_table or not column_mapping:
        raise ValueError("sync_config 缺少 source_table 或 column_mapping")

    url = _build_source_connection_url(source)
    engine = sa_create_engine(url, pool_pre_ping=True)

    try:
        with engine.connect() as conn:
            # 构建查询：SELECT 源列 FROM 源表 [WHERE filter]
            source_columns = list(column_mapping.keys())
            cols_sql = ", ".join(source_columns)
            sql = f"SELECT {cols_sql} FROM {source_table}"
            if query_filter:
                sql += f" WHERE {query_filter}"

            logger.info(f"[DataSync] 执行查询: {sql}")
            result = conn.execute(sa_text(sql))
            rows_raw = result.fetchall()

            # 按 column_mapping 映射为标准字段名
            rows = []
            for row in rows_raw:
                mapped = {}
                for src_col, std_col in column_mapping.items():
                    mapped[std_col] = getattr(row, src_col, None)
                rows.append(mapped)

            logger.info(f"[DataSync] 从 {source.name} 提取 {len(rows)} 行")
            return rows

    finally:
        engine.dispose()


# ============================================================
# 辅助函数：过滤有效行
# ============================================================

def _filter_valid_rows(rows: List[Dict[str, Any]]) -> List[Dict[str, Any]]:
    """
    根据基本规则过滤有效行（用于入库前的二次过滤）：
    - indicator_code / stat_period / province_code 不能为空
    - value 必须可转换为 float
    """
    valid = []
    for row in rows:
        indicator_code = str(row.get("indicator_code", "")).strip()
        stat_period = str(row.get("stat_period", "")).strip()
        province_code = str(row.get("province_code", "")).strip()
        value = row.get("value")

        if not indicator_code or not stat_period or not province_code or value is None:
            continue
        try:
            float(value)
        except (ValueError, TypeError):
            continue

        valid.append(row)
    return valid


# ============================================================
# 辅助函数：入库（MERGE 策略）
# ============================================================

def _upsert_valid_rows(db: Session, rows: List[Dict[str, Any]]) -> int:
    """
    将校验通过的原始行写入 IndicatorWideTable。

    MERGE 策略：相同 (indicator_code, stat_period, province_code, city_code)
    的记录如果已存在则更新 value，否则插入新记录。
    """
    inserted = 0
    for row in rows:
        existing = (
            db.query(IndicatorWideTable)
            .filter(
                IndicatorWideTable.indicator_code == row.get("indicator_code"),
                IndicatorWideTable.stat_period == row.get("stat_period"),
                IndicatorWideTable.province_code == row.get("province_code"),
                IndicatorWideTable.city_code == row.get("city_code", ""),
            )
            .first()
        )

        if existing:
            existing.value = float(row.get("value", 0))
        else:
            record = IndicatorWideTable(
                indicator_code=row.get("indicator_code", ""),
                stat_period=row.get("stat_period", ""),
                province_code=row.get("province_code", ""),
                city_code=row.get("city_code", ""),
                value=float(row.get("value", 0)),
            )
            db.add(record)

        inserted += 1

    db.commit()
    return inserted


# ============================================================
# 同步主流程（公共入口）
# ============================================================

def run_sync_for_source(source: IngestionSource, db: Session) -> IngestionTaskLog:
    """
    对单个数据源执行完整同步流程：

    1. 创建任务日志（running）
    2. 连接源端并提取数据
    3. 执行质量校验
    4. 校验通过 → 过滤 → 入库（MERGE）
       校验不通过 → 阻断入库，记录原因
    5. 更新任务日志和源端 last_sync_time
    6. 异常时标记源状态为 error

    返回：IngestionTaskLog（调用方可通过 .status / .record_count / .error_msg 获取结果）
    """
    # 1. 创建任务日志
    task_log = IngestionTaskLog(
        source_id=source.id,
        status=TaskStatus.running,
        start_time=datetime.utcnow(),
    )
    db.add(task_log)
    db.commit()
    db.refresh(task_log)

    try:
        # 2. 从源端提取数据
        rows = _fetch_from_source(source)

        # 3. 质量校验
        quality_result = run_quality_checks(rows)

        # 4. 构建结果消息
        result_msg = "; ".join(quality_result.details)

        if quality_result.passed and quality_result.valid_rows > 0:
            # 过滤无效行后入库
            valid_rows = _filter_valid_rows(rows)
            record_count = _upsert_valid_rows(db, valid_rows)

            task_log.status = TaskStatus.success
            task_log.record_count = record_count
            task_log.error_msg = result_msg
            logger.info(
                f"[DataSync] 源 #{source.id} ({source.name}) "
                f"同步成功，入库 {record_count} 条"
            )
        else:
            task_log.status = TaskStatus.failed
            task_log.record_count = 0
            task_log.error_msg = f"质量校验未通过 → {result_msg}"
            logger.warning(
                f"[DataSync] 源 #{source.id} ({source.name}) "
                f"校验未通过: {result_msg}"
            )

        task_log.end_time = datetime.utcnow()

        # 更新源最近同步时间
        source.last_sync_time = task_log.end_time
        db.commit()
        db.refresh(task_log)

        return task_log

    except Exception as exc:
        logger.exception(f"[DataSync] 同步源 {source.id} ({source.name}) 异常: {exc}")

        task_log.status = TaskStatus.failed
        task_log.error_msg = f"同步异常: {str(exc)}"
        task_log.end_time = datetime.utcnow()
        source.status = SourceStatus.error
        db.commit()

        return task_log
