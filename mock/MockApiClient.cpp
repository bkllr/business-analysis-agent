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
