#pragma once
#include <QString>

namespace Constants {

// ============================================================
// 用户角色枚举
// ============================================================
enum class Role {
    Unknown = 0,
    GroupAdmin,       // 集团管理层（全国数据）
    IndicatorAdmin,   // 指标管理员（全国指标元数据）
    PlatformAdmin,    // 平台管理员（全权限）
    ProvinceBiz,      // 省公司业务人员（本省数据）
    CityBiz,          // 地市业务人员（本地市数据）
    OpsAdmin          // 运维管理员（系统配置）
};

// ============================================================
// 图表类型枚举
// ============================================================
enum class ChartType {
    Line,             // 折线图（时序趋势）
    Bar,              // 柱状图（分类对比）
    Pie,              // 饼图（占比）
    Gauge,            // 仪表盘（完成率）
    HorizontalBar     // 条形图（排名）
};

// ============================================================
// 分析类型枚举
// ============================================================
enum class AnalysisType {
    YoY,      // 同比
    MoM,      // 环比
    Trend,    // 趋势
    Ranking,  // 排名
    Anomaly   // 异常检测
};

// ============================================================
// 异常标记枚举
// ============================================================
enum class AnomalyFlag {
    None,
    RedArrow,    // 指标下降/超阈值（负向）
    GreenArrow   // 指标上升（正向）
};

// ============================================================
// 报告类型枚举
// ============================================================
enum class ReportType {
    Word,
    PDF
};

// ============================================================
// 数据源类型枚举
// ============================================================
enum class DbType {
    MySQL,
    Oracle,
    PostgreSQL,
    REST
};

// ============================================================
// API 路径常量
// ============================================================
namespace Api {
    // 认证
    inline const QString LOGIN            = "/api/auth/login";
    inline const QString REFRESH_TOKEN    = "/api/auth/refresh";
    inline const QString LOGOUT           = "/api/auth/logout";

    // 智能问数
    inline const QString NATURAL_QUERY    = "/api/query/natural";
    inline const QString QUERY_HISTORY    = "/api/query/history";

    // 智能分析
    inline const QString ANALYSIS_YOY     = "/api/analysis/yoy";
    inline const QString ANALYSIS_MOM     = "/api/analysis/mom";
    inline const QString ANALYSIS_TREND   = "/api/analysis/trend";
    inline const QString ANALYSIS_RANKING = "/api/analysis/ranking";
    inline const QString ANALYSIS_ANOMALY = "/api/analysis/anomaly";
    inline const QString ANALYSIS_FORECAST = "/api/analysis/forecast";

    // 指标管理
    inline const QString INDICATORS       = "/api/indicators";
    inline const QString INDICATOR_CATS   = "/api/indicators/categories";
    inline const QString INDICATOR_CATALOG = "/api/indicators/catalog";

    // 数据接入
    inline const QString INGESTION_SOURCES = "/api/ingestion/sources";
    inline const QString INGESTION_LOGS    = "/api/ingestion/logs";
    inline const QString INGESTION_STATS   = "/api/ingestion/stats";

    // 报告
    inline const QString REPORT_GENERATE  = "/api/report/generate";
    inline const QString REPORT_TASKS     = "/api/report/tasks";
    inline const QString REPORT_MONTHS    = "/api/report/available-months";

    // 系统管理
    inline const QString ADMIN_USERS      = "/api/admin/users";
    inline const QString ADMIN_AUDIT_LOGS = "/api/admin/audit-logs";
    inline const QString ADMIN_TASKS      = "/api/admin/tasks/status";
} // namespace Api

// ============================================================
// HTTP 响应码
// ============================================================
namespace HttpCode {
    inline const int OK          = 200;
    inline const int BAD_REQUEST = 400;
    inline const int UNAUTHORIZED = 401;
    inline const int FORBIDDEN   = 403;
    inline const int NOT_FOUND   = 404;
    inline const int SERVER_ERROR = 500;
} // namespace HttpCode

// ============================================================
// 默认配置
// ============================================================
namespace Defaults {
    inline const QString BASE_URL         = "http://localhost:8000";
    inline const int     API_TIMEOUT_MS   = 30000;
    inline const int     UPLOAD_TIMEOUT_MS = 30000;
    inline const int     MOCK_DELAY_MIN   = 200;
    inline const int     MOCK_DELAY_MAX   = 500;
    inline const int     MAX_CONTEXT_ROUNDS = 3;
} // namespace Defaults

// ============================================================
// 角色与中文名称映射辅助函数
// ============================================================
inline QString roleToString(Role role) {
    switch (role) {
    case Role::GroupAdmin:     return "集团管理层";
    case Role::IndicatorAdmin: return "指标管理员";
    case Role::PlatformAdmin:  return "平台管理员";
    case Role::ProvinceBiz:    return "省公司业务人员";
    case Role::CityBiz:        return "地市业务人员";
    case Role::OpsAdmin:       return "运维管理员";
    default:                   return "未知角色";
    }
}

inline Role stringToRole(const QString& str) {
    // 服务端返回 snake_case，同时兼容 PascalCase
    if (str == "group_admin"     || str == "GroupAdmin")     return Role::GroupAdmin;
    if (str == "indicator_admin" || str == "IndicatorAdmin") return Role::IndicatorAdmin;
    if (str == "platform_admin"  || str == "PlatformAdmin")  return Role::PlatformAdmin;
    if (str == "province_biz"    || str == "ProvinceBiz")    return Role::ProvinceBiz;
    if (str == "city_biz"        || str == "CityBiz")        return Role::CityBiz;
    if (str == "ops_admin"       || str == "OpsAdmin")       return Role::OpsAdmin;
    return Role::Unknown;
}

inline QString chartTypeToString(ChartType t) {
    switch (t) {
    case ChartType::Line:          return "Line";
    case ChartType::Bar:           return "Bar";
    case ChartType::Pie:           return "Pie";
    case ChartType::Gauge:         return "Gauge";
    case ChartType::HorizontalBar: return "HorizontalBar";
    default:                       return "Bar";
    }
}

inline ChartType stringToChartType(const QString& s) {
    // 服务端返回 snake_case，Mock 可能返回 PascalCase
    if (s == "line"           || s == "Line")           return ChartType::Line;
    if (s == "pie"            || s == "Pie")            return ChartType::Pie;
    if (s == "gauge"          || s == "Gauge")          return ChartType::Gauge;
    if (s == "horizontal_bar" || s == "HorizontalBar")  return ChartType::HorizontalBar;
    return ChartType::Bar;  // "bar", "Bar" 及未知值均默认为柱状图
}

inline QString dbTypeToString(DbType t) {
    switch (t) {
    case DbType::MySQL:      return "MySQL";
    case DbType::Oracle:     return "Oracle";
    case DbType::PostgreSQL: return "PostgreSQL";
    case DbType::REST:       return "REST";
    default:                 return "MySQL";
    }
}

inline DbType stringToDbType(const QString& s) {
    if (s == "Oracle")     return DbType::Oracle;
    if (s == "PostgreSQL") return DbType::PostgreSQL;
    if (s == "REST")       return DbType::REST;
    return DbType::MySQL;
}

} // namespace Constants
