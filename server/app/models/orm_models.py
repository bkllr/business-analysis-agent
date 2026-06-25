"""
SQLAlchemy ORM 模型定义
"""
from datetime import datetime
from sqlalchemy import (
    Column, Integer, String, Text, DateTime, Boolean,
    Float, ForeignKey, JSON, Enum as SAEnum
)
from sqlalchemy.orm import relationship
import enum
from ..database import Base


# ============================================================
# 枚举类型
# ============================================================
class UserRole(str, enum.Enum):
    group_admin     = "group_admin"       # 集团管理员
    province_biz    = "province_biz"      # 省公司业务
    city_biz        = "city_biz"          # 地市业务
    indicator_admin = "indicator_admin"   # 指标管理员
    platform_admin  = "platform_admin"    # 平台管理员
    ops_admin       = "ops_admin"         # 运维管理员


class DBType(str, enum.Enum):
    mysql  = "mysql"
    oracle = "oracle"
    pg     = "pg"
    rest   = "rest"


class SourceStatus(str, enum.Enum):
    active   = "active"
    inactive = "inactive"
    error    = "error"


class TaskStatus(str, enum.Enum):
    pending  = "pending"
    running  = "running"
    success  = "success"
    failed   = "failed"


class ReportType(str, enum.Enum):
    word = "word"
    pdf  = "pdf"


# ============================================================
# 用户表
# ============================================================
class User(Base):
    __tablename__ = "users"

    id            = Column(Integer, primary_key=True, index=True)
    username      = Column(String(64), unique=True, nullable=False, index=True)
    display_name  = Column(String(128), nullable=False, default="")
    hashed_password = Column(String(256), nullable=False)
    role          = Column(SAEnum(UserRole), nullable=False, default=UserRole.province_biz)
    province_codes = Column(JSON, default=list)   # ["BJ", "SH", ...]
    city_codes     = Column(JSON, default=list)
    is_active     = Column(Boolean, default=True)
    created_at    = Column(DateTime, default=datetime.utcnow)
    updated_at    = Column(DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)


# ============================================================
# 指标分类
# ============================================================
class IndicatorCategory(Base):
    __tablename__ = "indicator_categories"

    code        = Column(String(32), primary_key=True)
    name        = Column(String(128), nullable=False)
    parent_code = Column(String(32), ForeignKey("indicator_categories.code"), nullable=True)
    level       = Column(Integer, default=1)
    sort_order  = Column(Integer, default=0)

    indicators  = relationship("IndicatorDef", back_populates="category")


# ============================================================
# 指标定义
# ============================================================
class IndicatorDef(Base):
    __tablename__ = "indicator_definitions"

    id              = Column(Integer, primary_key=True, index=True)
    code            = Column(String(64), unique=True, nullable=False, index=True)
    name            = Column(String(128), nullable=False)
    unit            = Column(String(32), default="")
    category_code   = Column(String(32), ForeignKey("indicator_categories.code"))
    source_desc     = Column(Text, default="")
    calc_expression = Column(Text, default="")
    is_active       = Column(Boolean, default=True)
    created_at      = Column(DateTime, default=datetime.utcnow)
    updated_at      = Column(DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)

    category        = relationship("IndicatorCategory", back_populates="indicators")


# ============================================================
# 宽表（核心数据）
# ============================================================
class IndicatorWideTable(Base):
    __tablename__ = "indicator_wide_table"

    id              = Column(Integer, primary_key=True, index=True)
    indicator_code  = Column(String(64), nullable=False, index=True)
    stat_period     = Column(String(10), nullable=False, index=True)  # "2024-05"
    province_code   = Column(String(10), nullable=False, index=True)
    city_code       = Column(String(10), default="")
    department_code = Column(String(32), default="")
    value           = Column(Float, nullable=False)
    created_at      = Column(DateTime, default=datetime.utcnow)


# ============================================================
# 数据接入源
# ============================================================
class IngestionSource(Base):
    __tablename__ = "ingestion_sources"

    id             = Column(Integer, primary_key=True, index=True)
    name           = Column(String(128), nullable=False)
    db_type        = Column(SAEnum(DBType), nullable=False)
    host           = Column(String(256), default="")
    port           = Column(Integer, default=3306)
    database_name  = Column(String(128), default="")
    username       = Column(String(128), default="")
    password       = Column(String(256), default="")   # 生产环境应加密
    rest_url       = Column(String(512), default="")
    rest_headers   = Column(JSON, default=dict)
    sync_config    = Column(JSON, default=dict)         # {"source_table":"表名","column_mapping":{...}}
    status         = Column(SAEnum(SourceStatus), default=SourceStatus.inactive)
    last_sync_time = Column(DateTime, nullable=True)
    created_at     = Column(DateTime, default=datetime.utcnow)

    logs = relationship("IngestionTaskLog", back_populates="source")


# ============================================================
# 数据接入任务日志
# ============================================================
class IngestionTaskLog(Base):
    __tablename__ = "ingestion_task_logs"

    id           = Column(Integer, primary_key=True, index=True)
    source_id    = Column(Integer, ForeignKey("ingestion_sources.id"))
    start_time   = Column(DateTime, default=datetime.utcnow)
    end_time     = Column(DateTime, nullable=True)
    status       = Column(SAEnum(TaskStatus), default=TaskStatus.pending)
    record_count = Column(Integer, default=0)
    error_msg    = Column(Text, default="")

    source = relationship("IngestionSource", back_populates="logs")


# ============================================================
# 报告任务
# ============================================================
class ReportTask(Base):
    __tablename__ = "report_tasks"

    id          = Column(Integer, primary_key=True, index=True)
    month       = Column(String(10), nullable=False)    # "2024-05"
    report_type = Column(SAEnum(ReportType), nullable=False)
    status      = Column(SAEnum(TaskStatus), default=TaskStatus.pending)
    file_path   = Column(String(512), default="")
    created_by  = Column(Integer, ForeignKey("users.id"))
    create_time = Column(DateTime, default=datetime.utcnow)
    finish_time = Column(DateTime, nullable=True)


# ============================================================
# 审计日志
# ============================================================
class AuditLog(Base):
    __tablename__ = "audit_logs"

    id        = Column(Integer, primary_key=True, index=True)
    user_id   = Column(Integer, ForeignKey("users.id"), nullable=True)
    username  = Column(String(64), default="")
    action    = Column(String(128), nullable=False)
    target    = Column(String(256), default="")
    detail    = Column(Text, default="")
    ip_addr   = Column(String(64), default="")
    timestamp = Column(DateTime, default=datetime.utcnow, index=True)


# ============================================================
# 专题分析主题 (P1-2)
# ============================================================
class AnalysisTopic(Base):
    __tablename__ = "analysis_topics"

    id          = Column(Integer, primary_key=True, index=True)
    code        = Column(String(64), unique=True, nullable=False)
    name        = Column(String(128), nullable=False)
    description = Column(Text, default="")
    sections    = Column(JSON, default=list)   # [{"type":"trend","title":"...","indicator_code":"..."}]
    is_active   = Column(Boolean, default=True)
    created_at  = Column(DateTime, default=datetime.utcnow)


# ============================================================
# 报告模板 (P1-3)
# ============================================================
class ReportTemplate(Base):
    __tablename__ = "report_templates"

    id               = Column(Integer, primary_key=True, index=True)
    name             = Column(String(128), nullable=False)
    description      = Column(Text, default="")
    report_type      = Column(SAEnum(ReportType), nullable=False, default=ReportType.word)
    config           = Column(JSON, default=dict)
    schedule_enabled = Column(Boolean, default=False)
    schedule_cron    = Column(String(64), default="")
    is_active        = Column(Boolean, default=True)
    created_by       = Column(Integer, ForeignKey("users.id"))
    created_at       = Column(DateTime, default=datetime.utcnow)
    updated_at       = Column(DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)


# ============================================================
# 指标血缘与版本追溯 (P1-4)
# ============================================================
class IndicatorLineage(Base):
    """指标血缘关系：记录指标之间的上下游依赖"""
    __tablename__ = "indicator_lineage"

    id              = Column(Integer, primary_key=True, index=True)
    upstream_code   = Column(String(64), nullable=False, index=True)   # 上游指标
    downstream_code = Column(String(64), nullable=False, index=True)   # 下游指标
    relation_type   = Column(String(32), default="derived")            # derived/aggregated/input
    description     = Column(String(256), default="")
    created_at      = Column(DateTime, default=datetime.utcnow)


class IndicatorVersion(Base):
    """指标版本追溯：记录指标定义的每次变更"""
    __tablename__ = "indicator_versions"

    id             = Column(Integer, primary_key=True, index=True)
    indicator_code = Column(String(64), nullable=False, index=True)
    version        = Column(Integer, nullable=False)
    name           = Column(String(128))
    unit           = Column(String(32), default="")
    formula        = Column(Text, default="")       # 计算公式 / 采集规则描述
    changed_by     = Column(Integer, ForeignKey("users.id"))
    change_reason  = Column(String(256), default="")
    snapshot       = Column(JSON, default=dict)     # 变更时的完整快照
    created_at     = Column(DateTime, default=datetime.utcnow)
