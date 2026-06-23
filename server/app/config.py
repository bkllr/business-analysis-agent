"""
应用配置管理 - 使用 pydantic-settings 从 .env 加载
"""
from pydantic_settings import BaseSettings
from pydantic import field_validator
from functools import lru_cache


class Settings(BaseSettings):
    # 数据库
    database_url: str = "mysql+mysqlconnector://root:root@localhost:3306/business_analysis"

    # Redis
    redis_url: str = "redis://localhost:6379/0"

    # JWT
    jwt_secret_key: str = "dev-secret-key-change-in-production"
    jwt_algorithm: str = "HS256"
    jwt_access_token_expire_minutes: int = 480  # 8小时
    jwt_refresh_token_expire_days: int = 7

    # OpenAI / DeepSeek
    openai_api_key: str = ""
    openai_base_url: str = "https://api.deepseek.com"
    openai_model: str = "deepseek-chat"

    # 应用
    app_env: str = "development"
    app_host: str = "0.0.0.0"
    app_port: int = 8000
    app_debug: bool = True

    # 报告存储
    report_storage_path: str = "./storage/reports"

    # 异常检测
    anomaly_threshold_pct: float = 20.0   # 同比/环比变化率超过此值标记异常

    # 日志
    log_level: str = "INFO"

    class Config:
        env_file = ".env"
        env_file_encoding = "utf-8"
        case_sensitive = False


@lru_cache()
def get_settings() -> Settings:
    return Settings()


# 全局配置实例，供应用启动时直接使用
settings = get_settings()
