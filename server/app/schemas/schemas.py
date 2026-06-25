"""
Pydantic 请求/响应 Schema 定义
"""
from __future__ import annotations
from datetime import datetime
from typing import Any, Generic, List, Optional, TypeVar
from pydantic import BaseModel, Field
from ..models.orm_models import UserRole, DBType, SourceStatus, TaskStatus, ReportType


T = TypeVar("T")


# ============================================================
# 通用响应包装
# ============================================================
class ApiResponse(BaseModel, Generic[T]):
    code: int = 200
    message: str = "success"
    data: Optional[T] = None
    suggestions: List[str] = Field(default_factory=list)

    @classmethod
    def ok(cls, data: Any = None, message: str = "success", suggestions: list = None):
        return cls(code=200, message=message, data=data,
                   suggestions=suggestions or [])

    @classmethod
    def error(cls, message: str, code: int = 500):
        return cls(code=code, message=message, data=None)


# ============================================================
# 认证 Schemas
# ============================================================
class LoginRequest(BaseModel):
    username: str
    password: str


class TokenData(BaseModel):
    user_id: int
    username: str
    role: str
    province_codes: List[str] = []
    city_codes: List[str] = []


class UserInfo(BaseModel):
    id: int
    username: str
    display_name: str
    role: str
    province_codes: List[str]
    city_codes: List[str]
    created_at: Optional[str] = None

    class Config:
        from_attributes = True


class LoginResponse(BaseModel):
    token: str
    expires_at: str
    refresh_token: str
    user: UserInfo


class RefreshRequest(BaseModel):
    refresh_token: str


# ============================================================
# 智能问数 Schemas
# ============================================================
class ContextRound(BaseModel):
    query: str
    result_summary: str


class NaturalQueryRequest(BaseModel):
    query_text: str
    session_id: str
    context_rounds: List[ContextRound] = []


class ChartAnnotation(BaseModel):
    index: int
    label: str
    is_anomaly: bool = False


class ChartSeries(BaseModel):
    name: str
    data: List[float]


class ChartData(BaseModel):
    type: str       # line/bar/pie/horizontal_bar/gauge
    title: str
    labels: List[str] = []
    series: List[ChartSeries] = []
    unit: str = ""
    annotations: List[ChartAnnotation] = []


class QueryLogic(BaseModel):
    """查询逻辑透明度 - 对应 IQ-05"""
    description: str = ""             # 人类可读的查询说明
    sql_summary: str = ""              # SQL 逻辑摘要（脱敏后）
    indicator_name: str = ""           # 匹配到的指标中文名
    indicator_code: str = ""           # 匹配到的指标代码
    source_desc: str = ""              # 数据来源说明


class NaturalQueryResponse(BaseModel):
    answer_text: str = ""
    chart: Optional[ChartData] = None
    suggestions: List[str] = []
    query_logic: Optional[QueryLogic] = None  # IQ-05：查询逻辑透明度
    confidence: float = 0.0                    # 语义解析置信度 0.0~1.0
    parse_warning: str = ""                    # 解析警告（如"未识别指标，已使用默认"）


# ============================================================
# 智能分析 Schemas
# ============================================================
class AnalyzeRequest(BaseModel):
    indicator_code: str
    period: str           # "2024-05"
    province_code: str = ""
    city_code: str = ""   # 城市代码，非空时按市级分析


class AnalysisItem(BaseModel):
    label: str
    current: float
    previous: Optional[float] = None
    change_rate: Optional[float] = None
    anomaly_flag: bool = False


class AnalysisResponse(BaseModel):
    type: str             # yoy/mom/trend/ranking/anomaly
    title: str = ""
    items: List[AnalysisItem] = []
    chart: Optional[ChartData] = None


# ============================================================
# 指标管理 Schemas
# ============================================================
class IndicatorCategorySchema(BaseModel):
    code: str
    name: str
    parent_code: Optional[str] = None
    level: int = 1
    sort_order: int = 0

    class Config:
        from_attributes = True


class IndicatorDefSchema(BaseModel):
    id: int
    code: str
    name: str
    unit: str = ""
    category_code: Optional[str] = None
    source_desc: str = ""
    calc_expression: str = ""
    is_active: bool = True
    created_at: Optional[datetime] = None
    updated_at: Optional[datetime] = None

    class Config:
        from_attributes = True


class IndicatorCreateRequest(BaseModel):
    code: str
    name: str
    unit: str = ""
    category_code: str = ""
    source_desc: str = ""
    calc_expression: str = ""


class IndicatorUpdateRequest(BaseModel):
    name: Optional[str] = None
    unit: Optional[str] = None
    category_code: Optional[str] = None
    source_desc: Optional[str] = None
    calc_expression: Optional[str] = None


# ============================================================
# 数据接入 Schemas
# ============================================================
class IngestionSourceSchema(BaseModel):
    id: int
    name: str
    db_type: str
    host: str = ""
    port: int = 3306
    database_name: str = ""
    username: str = ""
    status: str = "inactive"
    sync_config: Optional[dict] = None
    last_sync_time: Optional[datetime] = None
    record_count: int = 0
    created_at: Optional[datetime] = None

    class Config:
        from_attributes = True


class IngestionSourceCreateRequest(BaseModel):
    name: str
    db_type: str
    host: str = ""
    port: int = 3306
    database_name: str = ""
    username: str = ""
    password: str = ""
    rest_url: str = ""
    rest_headers: dict = {}
    sync_config: Optional[dict] = None


class IngestionTaskLogSchema(BaseModel):
    id: int
    source_id: int
    start_time: Optional[datetime] = None
    end_time: Optional[datetime] = None
    status: str
    record_count: int = 0
    error_msg: str = ""

    class Config:
        from_attributes = True


# ============================================================
# 报告 Schemas
# ============================================================
class GenerateReportRequest(BaseModel):
    month: str    # "2024-05"
    type: str     # "word" | "pdf"


class ReportTaskSchema(BaseModel):
    id: int
    title: str = ""
    month: str
    type: str
    status: str
    status_display: str = ""
    file_path: str = ""
    create_time: Optional[datetime] = None
    finish_time: Optional[datetime] = None

    class Config:
        from_attributes = True


# ============================================================
# 系统管理 Schemas
# ============================================================
class UserSchema(BaseModel):
    id: int
    username: str
    display_name: str
    role: str
    province_codes: List[str] = []
    city_codes: List[str] = []
    is_active: bool = True
    created_at: Optional[datetime] = None

    class Config:
        from_attributes = True


class UpdateUserRoleRequest(BaseModel):
    role: str


class UpdateUserGeoRequest(BaseModel):
    province_codes: List[str] = []
    city_codes: List[str] = []


class AuditLogSchema(BaseModel):
    id: int
    username: str = ""
    action: str
    target: str = ""
    detail: str = ""
    ip_addr: str = ""
    timestamp: Optional[datetime] = None

    class Config:
        from_attributes = True


class TaskStatusItem(BaseModel):
    name: str
    status: str
    last_run: str = ""
    description: str = ""


class TaskStatusResponse(BaseModel):
    tasks: List[TaskStatusItem] = []
