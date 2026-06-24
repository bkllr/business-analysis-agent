#include "ApiClient.h"
#include "RequestBuilder.h"
#include "../config/AppConfig.h"
#include "../config/Constants.h"
#include <QNetworkReply>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>

ApiClient::ApiClient(const QString& baseUrl, QObject* parent)
    : IApiClient(parent)
    , m_manager(new QNetworkAccessManager(this))
    , m_baseUrl(baseUrl)
    , m_timeoutMs(AppConfig::instance()->apiTimeoutMs())
{
}

void ApiClient::setToken(const QString& token)
{
    m_token = token;
}

// ============================================================
// 通用请求辅助方法
// ============================================================
void ApiClient::connectReplyHandlers(QNetworkReply* reply,
                                     std::function<void(const ApiResponse&)> callback)
{
    // 超时定时器
    QTimer* timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->start(m_timeoutMs);

    connect(timer, &QTimer::timeout, this, [reply, timer, callback, this]() {
        reply->abort();
        timer->deleteLater();
        ApiResponse resp = ApiResponse::networkError("请求超时，请检查网络连接");
        callback(resp);
        emit errorOccurred(resp.message);
    });

    connect(reply, &QNetworkReply::finished, this, [reply, timer, callback, this]() {
        // 超时 abort 后 finished 信号会再次触发，此时跳过避免双回调
        if (reply->error() == QNetworkReply::OperationCanceledError) {
            reply->deleteLater();
            return;
        }

        timer->stop();
        timer->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            ApiResponse resp = ApiResponse::networkError(reply->errorString());
            callback(resp);
            emit errorOccurred(resp.message);
        } else {
            QByteArray data = reply->readAll();
            ApiResponse resp = ApiResponse::fromJson(data);

            // 处理 401 未授权
            if (resp.code == 401) {
                emit errorOccurred("登录已过期，请重新登录");
            }
            callback(resp);
        }
        reply->deleteLater();
    });
}

void ApiClient::postJson(const QString& path,
                         const QJsonObject& body,
                         std::function<void(const ApiResponse&)> callback)
{
    RequestBuilder builder(m_baseUrl);
    builder.setPath(path).setJsonBody(body);
    if (!m_token.isEmpty()) builder.setAuthHeader(m_token);
    QNetworkRequest req = builder.build();
    QNetworkReply* reply = m_manager->post(req, builder.bodyBytes());
    connectReplyHandlers(reply, callback);
}

void ApiClient::getJson(const QString& path,
                        const QMap<QString, QString>& params,
                        std::function<void(const ApiResponse&)> callback)
{
    RequestBuilder builder(m_baseUrl);
    builder.setPath(path);
    for (auto it = params.constBegin(); it != params.constEnd(); ++it) {
        builder.addQueryParam(it.key(), it.value());
    }
    if (!m_token.isEmpty()) builder.setAuthHeader(m_token);
    QNetworkRequest req = builder.build();
    QNetworkReply* reply = m_manager->get(req);
    connectReplyHandlers(reply, callback);
}

void ApiClient::putJson(const QString& path,
                        const QJsonObject& body,
                        std::function<void(const ApiResponse&)> callback)
{
    RequestBuilder builder(m_baseUrl);
    builder.setPath(path).setJsonBody(body);
    if (!m_token.isEmpty()) builder.setAuthHeader(m_token);
    QNetworkRequest req = builder.build();
    QNetworkReply* reply = m_manager->put(req, builder.bodyBytes());
    connectReplyHandlers(reply, callback);
}

void ApiClient::deleteJson(const QString& path,
                           std::function<void(const ApiResponse&)> callback)
{
    RequestBuilder builder(m_baseUrl);
    builder.setPath(path);
    if (!m_token.isEmpty()) builder.setAuthHeader(m_token);
    QNetworkRequest req = builder.build();
    QNetworkReply* reply = m_manager->deleteResource(req);
    connectReplyHandlers(reply, callback);
}

// ============================================================
// 认证
// ============================================================
void ApiClient::login(const QString& username, const QString& password)
{
    QJsonObject body;
    body["username"] = username;
    body["password"] = password;
    postJson(Constants::Api::LOGIN, body, [this](const ApiResponse& r) {
        emit loginFinished(r);
    });
}

void ApiClient::refreshToken(const QString& rt)
{
    QJsonObject body;
    body["refresh_token"] = rt;
    postJson(Constants::Api::REFRESH_TOKEN, body, [this](const ApiResponse& r) {
        emit refreshTokenFinished(r);
    });
}

// ============================================================
// 智能问数
// ============================================================
void ApiClient::naturalQuery(const QString& queryText,
                             const QString& sessionId,
                             const QList<QPair<QString, QString>>& contextRounds)
{
    QJsonObject body;
    body["query_text"] = queryText;
    body["session_id"] = sessionId;

    QJsonArray ctxArr;
    for (const auto& round : contextRounds) {
        QJsonObject r;
        r["query"]          = round.first;
        r["result_summary"] = round.second;
        ctxArr.append(r);
    }
    body["context_rounds"] = ctxArr;

    postJson(Constants::Api::NATURAL_QUERY, body, [this](const ApiResponse& r) {
        emit naturalQueryFinished(r);
    });
}

// ============================================================
// 智能分析
// ============================================================
void ApiClient::analyze(const QString& indicatorCode,
                        const QString& analysisType,
                        const QString& period,
                        const QString& provinceCode,
                        const QString& cityCode)
{
    QJsonObject body;
    body["indicator_code"] = indicatorCode;
    body["period"]         = period;
    if (!provinceCode.isEmpty()) body["province_code"] = provinceCode;
    if (!cityCode.isEmpty())     body["city_code"]     = cityCode;

    QString path = "/api/analysis/" + analysisType;
    postJson(path, body, [this](const ApiResponse& r) {
        emit analyzeFinished(r);
    });
}

// ============================================================
// 指标管理
// ============================================================
void ApiClient::getIndicators(const QString& categoryCode, const QString& search)
{
    QMap<QString, QString> params;
    if (!categoryCode.isEmpty()) params["category"] = categoryCode;
    if (!search.isEmpty())       params["search"]   = search;
    getJson(Constants::Api::INDICATORS, params, [this](const ApiResponse& r) {
        emit indicatorsFinished(r);
    });
}

void ApiClient::getIndicatorCategories()
{
    getJson(Constants::Api::INDICATOR_CATS, {}, [this](const ApiResponse& r) {
        emit indicatorCategoriesFinished(r);
    });
}

void ApiClient::getIndicatorCatalog(const QString& search)
{
    QMap<QString, QString> params;
    if (!search.isEmpty()) params["search"] = search;
    getJson(Constants::Api::INDICATOR_CATALOG, params, [this](const ApiResponse& r) {
        emit indicatorCatalogFinished(r);
    });
}

void ApiClient::createIndicator(const QJsonObject& data)
{
    postJson(Constants::Api::INDICATORS, data, [this](const ApiResponse& r) {
        emit createIndicatorFinished(r);
    });
}

void ApiClient::updateIndicator(const QString& code, const QJsonObject& data)
{
    putJson(Constants::Api::INDICATORS + "/" + code, data, [this](const ApiResponse& r) {
        emit updateIndicatorFinished(r);
    });
}

// ============================================================
// 数据接入
// ============================================================
void ApiClient::getIngestionSources()
{
    getJson(Constants::Api::INGESTION_SOURCES, {}, [this](const ApiResponse& r) {
        emit ingestionSourcesFinished(r);
    });
}

void ApiClient::createIngestionSource(const QJsonObject& data)
{
    postJson(Constants::Api::INGESTION_SOURCES, data, [this](const ApiResponse& r) {
        emit createIngestionSourceFinished(r);
    });
}

void ApiClient::updateIngestionSource(int id, const QJsonObject& data)
{
    putJson(Constants::Api::INGESTION_SOURCES + "/" + QString::number(id), data,
            [this](const ApiResponse& r) { emit updateIngestionSourceFinished(r); });
}

void ApiClient::testIngestionSource(int id)
{
    postJson(Constants::Api::INGESTION_SOURCES + "/" + QString::number(id) + "/test", {},
             [this](const ApiResponse& r) { emit testIngestionSourceFinished(r); });
}

void ApiClient::syncIngestionSource(int id)
{
    postJson(Constants::Api::INGESTION_SOURCES + "/" + QString::number(id) + "/sync", {},
             [this](const ApiResponse& r) { emit syncIngestionSourceFinished(r); });
}

void ApiClient::getIngestionLogs(int sourceId, int limit)
{
    QMap<QString, QString> params;
    if (sourceId > 0) params["source_id"] = QString::number(sourceId);
    params["limit"] = QString::number(limit);
    getJson(Constants::Api::INGESTION_LOGS, params, [this](const ApiResponse& r) {
        emit ingestionLogsFinished(r);
    });
}

void ApiClient::deleteIngestionSource(int id)
{
    QString path = QString("%1/%2").arg(Constants::Api::INGESTION_SOURCES).arg(id);
    deleteJson(path, [this](const ApiResponse& r) {
        emit deleteIngestionSourceFinished(r);
    });
}

void ApiClient::getIngestionStats()
{
    getJson(Constants::Api::INGESTION_STATS, {}, [this](const ApiResponse& r) {
        emit ingestionStatsFinished(r);
    });
}

// ============================================================
// 报告
// ============================================================
void ApiClient::generateReport(const QString& month, const QString& reportType)
{
    QJsonObject body;
    body["month"] = month;
    body["type"]  = reportType;
    postJson(Constants::Api::REPORT_GENERATE, body, [this](const ApiResponse& r) {
        emit reportGenerateFinished(r);
    });
}

void ApiClient::getReportTasks(int limit)
{
    QMap<QString, QString> params;
    params["limit"] = QString::number(limit);
    getJson(Constants::Api::REPORT_TASKS, params, [this](const ApiResponse& r) {
        emit reportTasksFinished(r);
    });
}

void ApiClient::downloadReport(int taskId, const QString& savePath)
{
    RequestBuilder builder(m_baseUrl);
    builder.setPath(Constants::Api::REPORT_TASKS + "/" + QString::number(taskId) + "/download");
    if (!m_token.isEmpty()) builder.setAuthHeader(m_token);
    QNetworkRequest req = builder.build();
    QNetworkReply* reply = m_manager->get(req);

    // 下载使用更长超时
    QTimer* timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->start(60000);

    connect(timer, &QTimer::timeout, this, [reply, timer, this]() {
        reply->abort();
        timer->deleteLater();
        emit downloadReportFinished(false, QString(), "下载超时");
    });

    connect(reply, &QNetworkReply::finished, this, [reply, timer, savePath, this]() {
        timer->stop();
        timer->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            QByteArray body = reply->readAll();
            QString detail = QString::fromUtf8(body);
            if (statusCode == 403) {
                emit downloadReportFinished(false, QString(), "无权下载该报告（403）");
            } else if (statusCode == 401) {
                emit downloadReportFinished(false, QString(), "登录已过期，请重新登录");
            } else {
                emit downloadReportFinished(false, QString(), detail.isEmpty() ? reply->errorString() : detail);
            }
        } else {
            QByteArray fileData = reply->readAll();
            QFile file(savePath);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(fileData);
                file.close();
                emit downloadReportFinished(true, savePath, QString());
            } else {
                emit downloadReportFinished(false, QString(), "无法写入文件: " + savePath);
            }
        }
        reply->deleteLater();
    });
}

void ApiClient::getAvailableMonths()
{
    getJson(Constants::Api::REPORT_MONTHS, {}, [this](const ApiResponse& r) {
        emit availableMonthsFinished(r);
    });
}

// ============================================================
// 系统管理
// ============================================================
void ApiClient::getUsers(const QString& role, const QString& search)
{
    QMap<QString, QString> params;
    if (!role.isEmpty())   params["role"]   = role;
    if (!search.isEmpty()) params["search"] = search;
    getJson(Constants::Api::ADMIN_USERS, params, [this](const ApiResponse& r) {
        emit usersFinished(r);
    });
}

void ApiClient::updateUserRole(int userId, const QString& role)
{
    QJsonObject body;
    body["role"] = role;
    putJson(Constants::Api::ADMIN_USERS + "/" + QString::number(userId) + "/role", body,
            [this](const ApiResponse& r) { emit updateUserRoleFinished(r); });
}

void ApiClient::updateUserGeo(int userId,
                              const QStringList& provinceCodes,
                              const QStringList& cityCodes)
{
    QJsonObject body;
    body["province_codes"] = QJsonArray::fromStringList(provinceCodes);
    body["city_codes"]     = QJsonArray::fromStringList(cityCodes);
    putJson(Constants::Api::ADMIN_USERS + "/" + QString::number(userId) + "/geo", body,
            [this](const ApiResponse& r) { emit updateUserGeoFinished(r); });
}

void ApiClient::getAuditLogs(const QString& startDate,
                             const QString& endDate,
                             int limit,
                             const QString& userId)
{
    QMap<QString, QString> params;
    if (!startDate.isEmpty()) params["start_date"] = startDate;
    if (!endDate.isEmpty())   params["end_date"]   = endDate;
    if (!userId.isEmpty())    params["user_id"]    = userId;
    params["limit"] = QString::number(limit);
    getJson(Constants::Api::ADMIN_AUDIT_LOGS, params, [this](const ApiResponse& r) {
        emit auditLogsFinished(r);
    });
}

void ApiClient::getTaskStatus()
{
    getJson(Constants::Api::ADMIN_TASKS, {}, [this](const ApiResponse& r) {
        emit taskStatusFinished(r);
    });
}
