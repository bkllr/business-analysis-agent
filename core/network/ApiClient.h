#pragma once
#include "IApiClient.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

// ============================================================
// ApiClient - 真实 HTTP 网络实现
// ============================================================
class ApiClient : public IApiClient
{
    Q_OBJECT
public:
    explicit ApiClient(const QString& baseUrl, QObject* parent = nullptr);
    ~ApiClient() override = default;

    // 认证
    void login(const QString& username, const QString& password) override;
    void refreshToken(const QString& refreshToken) override;

    // 智能问数
    void naturalQuery(const QString& queryText,
                      const QString& sessionId,
                      const QList<QPair<QString, QString>>& contextRounds) override;

    // 智能分析
    void analyze(const QString& indicatorCode,
                 const QString& analysisType,
                 const QString& period,
                 const QString& provinceCode = QString(),
                 const QString& cityCode = QString()) override;
    void forecast(const QString& indicatorCode,
                  const QString& period,
                  const QString& provinceCode = QString(),
                  const QString& cityCode = QString()) override;

    // P1-1
    void analyzeRootCause(const QString& indicatorCode, const QString& period,
                          const QString& provinceCode = QString(), int topN = 5) override;
    // P1-2
    void getTopics() override;
    void analyzeTopic(const QString& topicCode, const QString& period,
                      const QString& provinceCode = QString()) override;

    // 指标管理
    void getIndicators(const QString& categoryCode = QString(),
                       const QString& search = QString()) override;
    void getIndicatorCategories() override;
    void getIndicatorCatalog(const QString& search = QString()) override;
    void createIndicator(const QJsonObject& indicatorData) override;
    void updateIndicator(const QString& code, const QJsonObject& indicatorData) override;

    // P1-4
    void getIndicatorLineage(const QString& code) override;
    void addLineageRelation(const QString& code, const QString& upstreamCode,
                             const QString& relationType = "derived",
                             const QString& description = "") override;
    void deleteLineageRelation(const QString& code, int relationId) override;
    void getIndicatorVersions(const QString& code) override;
    void createIndicatorVersion(const QString& code, const QString& changeReason) override;

    // 数据接入
    void getIngestionSources() override;
    void createIngestionSource(const QJsonObject& sourceData) override;
    void updateIngestionSource(int id, const QJsonObject& sourceData) override;
    void deleteIngestionSource(int id) override;
    void testIngestionSource(int id) override;
    void syncIngestionSource(int id) override;
    void getIngestionLogs(int sourceId = 0, int limit = 20) override;
    void getIngestionStats() override;

    // P1-5
    void uploadCsv(int sourceId, const QString& filePath) override;

    // 报告
    void generateReport(const QString& month, const QString& reportType) override;
    void getReportTasks(int limit = 10) override;
    void downloadReport(int taskId, const QString& savePath) override;
    void getAvailableMonths() override;

    // P1-3
    void getReportTemplates() override;
    void createReportTemplate(const QJsonObject& data) override;
    void updateReportTemplate(int id, const QJsonObject& data) override;
    void deleteReportTemplate(int id) override;
    void generateFromTemplate(int templateId, const QString& month) override;

    // 系统管理
    void getUsers(const QString& role = QString(),
                  const QString& search = QString()) override;
    void updateUserRole(int userId, const QString& role) override;
    void updateUserGeo(int userId,
                       const QStringList& provinceCodes,
                       const QStringList& cityCodes) override;
    void getAuditLogs(const QString& startDate = QString(),
                      const QString& endDate = QString(),
                      int limit = 50,
                      const QString& userId = QString()) override;
    void getTaskStatus() override;

    // 设置 JWT Token
    void setToken(const QString& token);

private:
    // 通用 POST 请求
    void postJson(const QString& path,
                  const QJsonObject& body,
                  std::function<void(const ApiResponse&)> callback,
                  int timeoutMs = 0);

    // 通用 GET 请求
    void getJson(const QString& path,
                 const QMap<QString, QString>& params,
                 std::function<void(const ApiResponse&)> callback);

    // 通用 PUT 请求
    void putJson(const QString& path,
                 const QJsonObject& body,
                 std::function<void(const ApiResponse&)> callback);

    // 通用 DELETE 请求
    void deleteJson(const QString& path,
                    std::function<void(const ApiResponse&)> callback);

    // 处理 reply 超时和错误
    void connectReplyHandlers(QNetworkReply* reply,
                              std::function<void(const ApiResponse&)> callback,
                              int timeoutMs = 0);

    QNetworkAccessManager* m_manager;
    QString                m_baseUrl;
    QString                m_token;
    int                    m_timeoutMs;
};
