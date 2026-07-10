#include "MockApiClient.h"
#include "MockDataProvider.h"
#include "../core/network/ApiResponse.h"
#include "../core/config/Constants.h"
#include <QTimer>
#include <QRandomGenerator>
#include <QJsonObject>
#include <QJsonDocument>

MockApiClient::MockApiClient(QObject* parent)
    : IApiClient(parent)
{
}

int MockApiClient::randomDelay() const
{
    return QRandomGenerator::global()->bounded(
        Constants::Defaults::MOCK_DELAY_MIN,
        Constants::Defaults::MOCK_DELAY_MAX);
}

void MockApiClient::emitResponseDelayed(std::function<void()> emitter)
{
    QTimer::singleShot(randomDelay(), this, emitter);
}

// ============================================================
// 认证
// ============================================================
void MockApiClient::login(const QString& username, const QString&)
{
    // 若用户名包含 "province" 或 "sc_"，返回省级用户数据
    QString mockKey = (username.contains("province") || username.startsWith("sc_") ||
                       username.startsWith("gd_"))
                      ? "login_province" : "login";
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath(mockKey));
    emitResponseDelayed([this, json]() {
        emit loginFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::refreshToken(const QString&)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("login"));
    emitResponseDelayed([this, json]() {
        emit refreshTokenFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// 智能问数
// ============================================================
void MockApiClient::naturalQuery(const QString& queryText,
                                  const QString&,
                                  const QList<QPair<QString, QString>>&)
{
    // 包含"趋势"/"历史"/"月度"的问题返回折线图数据
    QString mockKey = (queryText.contains("趋势") || queryText.contains("历史") ||
                       queryText.contains("月度") || queryText.contains("同比增速"))
                      ? "naturalQueryComplex" : "naturalQuery";
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath(mockKey));
    emitResponseDelayed([this, json]() {
        emit naturalQueryFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// 智能分析
// ============================================================
void MockApiClient::analyze(const QString&, const QString& analysisType,
                             const QString&, const QString&, const QString&)
{
    QString mockKey = "analyze_" + analysisType.toLower();
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath(mockKey));
    emitResponseDelayed([this, json]() {
        emit analyzeFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::forecast(const QString&, const QString&, const QString&, const QString&)
{
    QByteArray json = R"JSON({
  "code": 200,
  "message": "success",
  "data": {
    "type": "forecast",
    "title": "营业收入 轻量趋势预警（移动平均）",
    "items": [
      {"label":"2024-01","current":118.2,"previous":null,"change_rate":null,"anomaly_flag":false},
      {"label":"2024-02","current":121.4,"previous":null,"change_rate":null,"anomaly_flag":false},
      {"label":"2024-03","current":126.9,"previous":null,"change_rate":null,"anomaly_flag":false},
      {"label":"2024-04","current":130.1,"previous":null,"change_rate":null,"anomaly_flag":false},
      {"label":"2024-05","current":128.6,"previous":null,"change_rate":null,"anomaly_flag":false},
      {"label":"2024-06","current":132.8,"previous":null,"change_rate":null,"anomaly_flag":false},
      {"label":"2024-07","current":131.6,"previous":130.5,"change_rate":0.84,"anomaly_flag":false},
      {"label":"2024-08","current":132.4,"previous":130.5,"change_rate":1.46,"anomaly_flag":false},
      {"label":"2024-09","current":132.7,"previous":130.5,"change_rate":1.69,"anomaly_flag":false}
    ]
  }
})JSON";
    emitResponseDelayed([this, json]() {
        emit forecastFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// 指标管理
// ============================================================
void MockApiClient::getIndicators(const QString&, const QString&)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("indicators"));
    emitResponseDelayed([this, json]() {
        emit indicatorsFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getIndicatorCategories()
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("indicatorCategories"));
    emitResponseDelayed([this, json]() {
        emit indicatorCategoriesFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getIndicatorCatalog(const QString& search)
{
    // Mock 数据资产目录：按6大主题分组的指标，含记录数、最新周期等元信息
    Q_UNUSED(search);
    QByteArray json = R"JSON({
  "code": 200,
  "message": "success",
  "data": {
    "catalog": [
      {
        "category_code": "revenue",
        "category_name": "收入",
        "indicators": [
          {"code":"revenue","name":"营收","unit":"亿元","source_desc":"从财务系统月报表汇总计算","calc_expression":"SUM(营业收入)","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"cloud_revenue","name":"云业务收入","unit":"亿元","source_desc":"云业务收入明细表","calc_expression":"SUM(云业务收入)","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"broadband_revenue","name":"宽带收入","unit":"亿元","source_desc":"宽带业务收入月报","calc_expression":"SUM(宽带收入)","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"idc_revenue","name":"IDC收入","unit":"亿元","source_desc":"IDC数据中心收入明细","calc_expression":"SUM(IDC收入)","record_count":310,"latest_period":"2026-05","data_status":"T+1"},
          {"code":"gov_enterprise_revenue","name":"政企收入","unit":"亿元","source_desc":"政企业务收入汇总","calc_expression":"SUM(政企收入)","record_count":310,"latest_period":"2026-06","data_status":"最新"}
        ]
      },
      {
        "category_code": "customer",
        "category_name": "客户",
        "indicators": [
          {"code":"user_count","name":"用户数","unit":"万户","source_desc":"客户管理系统中活跃用户统计","calc_expression":"COUNT(DISTINCT user_id)","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"5g_user_count","name":"5G用户数","unit":"万户","source_desc":"5G套餐用户月度统计","calc_expression":"COUNT(DISTINCT user_id) WHERE network_type='5G'","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"mobile_user_count","name":"移动用户数","unit":"万户","source_desc":"移动业务用户总量","calc_expression":"COUNT(DISTINCT user_id) WHERE service_type='mobile'","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"broadband_user_count","name":"宽带用户数","unit":"万户","source_desc":"宽带业务用户统计","calc_expression":"COUNT(DISTINCT user_id) WHERE service_type='broadband'","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"customer_count","name":"客户数","unit":"万户","source_desc":"CRM系统客户总量","calc_expression":"COUNT(DISTINCT customer_id)","record_count":310,"latest_period":"2026-05","data_status":"T+1"}
        ]
      },
      {
        "category_code": "business_volume",
        "category_name": "业务量",
        "indicators": [
          {"code":"traffic_volume","name":"流量","unit":"PB","source_desc":"网络流量监控系统日汇总","calc_expression":"SUM(data_usage)","record_count":186,"latest_period":"2026-06","data_status":"最新"},
          {"code":"call_duration","name":"通话时长","unit":"万分钟","source_desc":"语音通话CDR汇总","calc_expression":"SUM(call_duration)","record_count":186,"latest_period":"2026-06","data_status":"最新"}
        ]
      },
      {
        "category_code": "network_quality",
        "category_name": "网络质量",
        "indicators": [
          {"code":"network_quality","name":"网络质量","unit":"分","source_desc":"网络质量综合评分","calc_expression":"AVG(quality_score)","record_count":310,"latest_period":"2026-06","data_status":"最新"},
          {"code":"drop_rate","name":"掉线率","unit":"%","source_desc":"网络掉线监控日志","calc_expression":"SUM(drop_count) / SUM(total_session) * 100","record_count":310,"latest_period":"2026-06","data_status":"最新"}
        ]
      },
      {
        "category_code": "service",
        "category_name": "装维服务",
        "indicators": [
          {"code":"complaint_count","name":"投诉量","unit":"件","source_desc":"客服系统投诉工单月度统计","calc_expression":"COUNT(DISTINCT complaint_id)","record_count":248,"latest_period":"2026-06","data_status":"最新"},
          {"code":"complaint_rate","name":"投诉率","unit":"件/万户","source_desc":"投诉量/用户数","calc_expression":"投诉量 / 用户数 * 10000","record_count":248,"latest_period":"2026-06","data_status":"最新"},
          {"code":"install_migration_count","name":"装移机工单量","unit":"件","source_desc":"装维系统工单月度统计","calc_expression":"COUNT(DISTINCT order_id)","record_count":248,"latest_period":"2026-05","data_status":"数据截至2026-05"},
          {"code":"timeout_rate","name":"工单超时率","unit":"%","source_desc":"装维工单超时比例","calc_expression":"SUM(timeout_count) / COUNT(order_id) * 100","record_count":248,"latest_period":"2026-06","data_status":"最新"},
          {"code":"fault_duration_avg","name":"故障处理时长","unit":"小时","source_desc":"故障处理记录","calc_expression":"AVG(resolution_time)","record_count":248,"latest_period":"2026-06","data_status":"最新"}
        ]
      },
      {
        "category_code": "fault_management",
        "category_name": "故障管理",
        "indicators": [
          {"code":"fault_count","name":"故障量","unit":"件","source_desc":"故障管理系统工单汇总","calc_expression":"COUNT(DISTINCT fault_id)","record_count":248,"latest_period":"2026-06","data_status":"最新"},
          {"code":"fault_order_count","name":"故障工单量","unit":"件","source_desc":"云网故障工单系统","calc_expression":"COUNT(DISTINCT order_id)","record_count":248,"latest_period":"2026-06","data_status":"最新"}
        ]
      }
    ],
    "total_categories": 6,
    "total_indicators": 20
  },
  "suggestions": []
})JSON";
    emitResponseDelayed([this, json]() {
        emit indicatorCatalogFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::createIndicator(const QJsonObject& data)
{
    // Mock 创建：返回成功并附上传入的数据
    QByteArray body = QJsonDocument(data).toJson();
    ApiResponse resp = ApiResponse::fromJson(
        R"({"code":200,"message":"创建成功","data":)" + body + "}");
    emitResponseDelayed([this, resp]() {
        emit createIndicatorFinished(resp);
    });
}

void MockApiClient::updateIndicator(const QString&, const QJsonObject& data)
{
    QByteArray body = QJsonDocument(data).toJson();
    ApiResponse resp = ApiResponse::fromJson(
        R"({"code":200,"message":"更新成功","data":)" + body + "}");
    emitResponseDelayed([this, resp]() {
        emit updateIndicatorFinished(resp);
    });
}

// ============================================================
// 数据接入
// ============================================================
void MockApiClient::getIngestionSources()
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("ingestionSources"));
    emitResponseDelayed([this, json]() {
        emit ingestionSourcesFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::createIngestionSource(const QJsonObject& data)
{
    QByteArray body = QJsonDocument(data).toJson();
    ApiResponse resp = ApiResponse::fromJson(
        R"({"code":200,"message":"创建成功","data":)" + body + "}");
    emitResponseDelayed([this, resp]() {
        emit createIngestionSourceFinished(resp);
    });
}

void MockApiClient::updateIngestionSource(int, const QJsonObject& data)
{
    QByteArray body = QJsonDocument(data).toJson();
    ApiResponse resp = ApiResponse::fromJson(
        R"({"code":200,"message":"更新成功","data":)" + body + "}");
    emitResponseDelayed([this, resp]() {
        emit updateIngestionSourceFinished(resp);
    });
}

void MockApiClient::testIngestionSource(int id)
{
    // id=3（客服API）模拟失败
    QByteArray json = (id == 3)
        ? R"({"code":200,"message":"success","data":{"status":"error","msg":"连接超时，请检查服务地址"}})"
        : R"({"code":200,"message":"success","data":{"status":"ok","msg":"连接成功"}})";
    emitResponseDelayed([this, json]() {
        emit testIngestionSourceFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::syncIngestionSource(int)
{
    QByteArray json = R"({"code":200,"message":"success","data":{"task_id":100,"status":"running"}})";
    emitResponseDelayed([this, json]() {
        emit syncIngestionSourceFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getIngestionLogs(int, int)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("ingestionLogs"));
    emitResponseDelayed([this, json]() {
        emit ingestionLogsFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::deleteIngestionSource(int id)
{
    QByteArray json = QString(R"({"code":200,"message":"删除成功","data":{"deleted":%1}})").arg(id).toUtf8();
    emitResponseDelayed([this, json]() {
        emit deleteIngestionSourceFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getIngestionStats()
{
    QByteArray json = R"({"code":200,"message":"success","data":{"sources":{"total":4,"active":3,"error":1},"tasks":{"total":16,"success":12,"failed":3,"running":1},"total_records":2000000,"last_success_time":"2026-06-19T13:24:42"}})";
    emitResponseDelayed([this, json]() {
        emit ingestionStatsFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// 报告
// ============================================================
void MockApiClient::generateReport(const QString& month, const QString& type)
{
    QByteArray json = QString(R"({"code":200,"message":"success","data":{"task_id":10,"status":"generating","month":"%1","type":"%2"}})").arg(month, type).toUtf8();
    emitResponseDelayed([this, json]() {
        emit reportGenerateFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getReportTasks(int)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("reports"));
    emitResponseDelayed([this, json]() {
        emit reportTasksFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::downloadReport(int, const QString& savePath)
{
    // Mock 下载：直接返回成功（实际不写文件）
    emitResponseDelayed([this, savePath]() {
        emit downloadReportFinished(true, savePath, QString());
    });
}

void MockApiClient::getAvailableMonths()
{
    QByteArray json = R"({"code":200,"message":"success","data":{"months":["2026-06","2026-05","2026-04","2026-03","2026-02","2026-01"]}})";
    emitResponseDelayed([this, json]() {
        emit availableMonthsFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// 系统管理
// ============================================================
void MockApiClient::getUsers(const QString&, const QString&)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("users"));
    emitResponseDelayed([this, json]() {
        emit usersFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::updateUserRole(int, const QString& role)
{
    QByteArray json = QString(R"({"code":200,"message":"角色已更新为%1","data":{}})").arg(role).toUtf8();
    emitResponseDelayed([this, json]() {
        emit updateUserRoleFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::updateUserGeo(int, const QStringList&, const QStringList&)
{
    QByteArray json = R"({"code":200,"message":"地理权限已更新","data":{}})";
    emitResponseDelayed([this, json]() {
        emit updateUserGeoFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getAuditLogs(const QString&, const QString&, int, const QString&)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("auditLogs"));
    emitResponseDelayed([this, json]() {
        emit auditLogsFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getTaskStatus()
{
    QByteArray json = R"({"code":200,"message":"success","data":{"tasks":[{"name":"业务系统主库接入","status":"running","last_run":"2024-05-19 02:00:00","description":"每日凌晨自动同步"},{"name":"网络运营数据接入","status":"success","last_run":"2024-05-19 02:15:00","description":"每日凌晨自动同步"},{"name":"集团5月报告生成","status":"running","last_run":"2024-05-19 08:00:00","description":"月报自动生成任务"}]}})";
    emitResponseDelayed([this, json]() {
        emit taskStatusFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// P1: 根因分析 & 专题
// ============================================================
void MockApiClient::analyzeRootCause(const QString&, const QString&, const QString&, int)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("analysis_yoy"));
    emitResponseDelayed([this, json]() {
        emit rootCauseFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getTopics()
{
    QByteArray json = R"({"code":200,"message":"success","data":{"items":[
        {"code":"revenue_anomaly","name":"营收异常分析","category":"revenue"},
        {"code":"user_churn","name":"用户流失分析","category":"customer"},
        {"code":"network_fault","name":"网络故障分析","category":"network"}
    ]}})";
    emitResponseDelayed([this, json]() {
        emit topicAnalysisFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::analyzeTopic(const QString& topicCode, const QString&, const QString&)
{
    QByteArray json = MockDataProvider::loadJson(MockDataProvider::instance()->getPath("analysis_trend"));
    emitResponseDelayed([this, json, topicCode]() {
        Q_UNUSED(topicCode);
        emit topicAnalysisFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// P1: 报告模板管理
// ============================================================
void MockApiClient::getReportTemplates()
{
    QByteArray json = R"({"code":200,"message":"success","data":{"items":[
        {"id":1,"name":"月度经营分析报告","report_type":"word","schedule_enabled":true,"schedule_cron":"0 0 5 * *"},
        {"id":2,"name":"季度营收简报","report_type":"pdf","schedule_enabled":false,"schedule_cron":""}
    ]}})";
    emitResponseDelayed([this, json]() {
        emit reportTemplatesFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::createReportTemplate(const QJsonObject& data)
{
    QByteArray json = QString(R"({"code":200,"message":"模板创建成功","data":{"id":99}})").toUtf8();
    Q_UNUSED(data);
    emitResponseDelayed([this, json]() {
        emit reportTemplateActionFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::updateReportTemplate(int id, const QJsonObject& data)
{
    Q_UNUSED(id); Q_UNUSED(data);
    QByteArray json = R"({"code":200,"message":"模板更新成功","data":{}})";
    emitResponseDelayed([this, json]() {
        emit reportTemplateActionFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::deleteReportTemplate(int id)
{
    Q_UNUSED(id);
    QByteArray json = R"({"code":200,"message":"模板删除成功","data":{}})";
    emitResponseDelayed([this, json]() {
        emit reportTemplateActionFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::generateFromTemplate(int templateId, const QString& month)
{
    QByteArray json = QString(R"({"code":200,"message":"success","data":{"task_id":20,"status":"generating","template_id":%1,"month":"%2"}})").arg(templateId).arg(month).toUtf8();
    emitResponseDelayed([this, json]() {
        emit generateFromTemplateFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// P1: 指标血缘 & 版本
// ============================================================
void MockApiClient::getIndicatorLineage(const QString&)
{
    QByteArray json = R"({"code":200,"message":"success","data":{"items":[
        {"id":1,"upstream_code":"cloud_revenue","upstream_name":"云业务收入","relation":"派生","description":"按业务类型拆分"},
        {"id":2,"upstream_code":"broadband_revenue","upstream_name":"宽带收入","relation":"派生","description":"按业务类型拆分"}
    ]}})";
    emitResponseDelayed([this, json]() {
        emit indicatorLineageFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::addLineageRelation(const QString&, const QString&, const QString&, const QString&)
{
    QByteArray json = R"({"code":200,"message":"血缘关系添加成功","data":{}})";
    emitResponseDelayed([this, json]() {
        emit lineageActionFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::deleteLineageRelation(const QString&, int)
{
    QByteArray json = R"({"code":200,"message":"血缘关系删除成功","data":{}})";
    emitResponseDelayed([this, json]() {
        emit lineageActionFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::getIndicatorVersions(const QString&)
{
    QByteArray json = R"({"code":200,"message":"success","data":{"items":[
        {"version":3,"code":"revenue","name":"营收","unit":"亿元","change_reason":"更新计算口径：计入政企业务","created_at":"2026-05-15T10:00:00"},
        {"version":2,"code":"revenue","name":"营收","unit":"亿元","change_reason":"更新数据源：新增云业务系统","created_at":"2026-01-10T08:30:00"},
        {"version":1,"code":"revenue","name":"营收","unit":"亿元","change_reason":"初始版本","created_at":"2025-06-01T09:00:00"}
    ]}})";
    emitResponseDelayed([this, json]() {
        emit indicatorVersionsFinished(ApiResponse::fromJson(json));
    });
}

void MockApiClient::createIndicatorVersion(const QString&, const QString&)
{
    QByteArray json = R"({"code":200,"message":"版本创建成功","data":{"version":4}})";
    emitResponseDelayed([this, json]() {
        emit createVersionFinished(ApiResponse::fromJson(json));
    });
}

// ============================================================
// P1: CSV 上传
// ============================================================
void MockApiClient::uploadCsv(int sourceId, const QString& filePath)
{
    QByteArray json = QString(R"({"code":200,"message":"CSV上传成功","data":{"source_id":%1,"file":"%2","rows_imported":1500}})").arg(sourceId).arg(filePath).toUtf8();
    emitResponseDelayed([this, json]() {
        emit uploadCsvFinished(ApiResponse::fromJson(json));
    });
}

