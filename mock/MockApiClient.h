#pragma once
#include "../core/network/IApiClient.h"

// ============================================================
// MockApiClient - IApiClient 的 Mock 实现
// 每个方法从对应 JSON 文件读取数据，用 QTimer 模拟网络延迟后发信号
// ============================================================
class MockApiClient : public IApiClient
{
    Q_OBJECT
public:
    explicit MockApiClient(QObject* parent = nullptr);
    ~MockApiClient() override = default;

    void login(const QString& username, const QString& password) override;
    void refreshToken(const QString& refreshToken) override;

    void naturalQuery(const QString& queryText,
                      const QString& sessionId,
                      const QList<QPair<QString, QString>>& contextRounds) override;

    void analyze(const QString& indicatorCode,
                 const QString& analysisType,
                 const QString& period,
                 const QString& provinceCode = QString(),
                 const QString& cityCode = QString()) override;
    void forecast(const QString& indicatorCode,
                  const QString& period,
                  const QString& provinceCode = QString(),
                  const QString& cityCode = QString()) override;

    void getIndicators(const QString& categoryCode = QString(),
                       const QString& search = QString()) override;
    void getIndicatorCategories() override;
    void getIndicatorCatalog(const QString& search = QString()) override;
    void createIndicator(const QJsonObject& indicatorData) override;
    void updateIndicator(const QString& code, const QJsonObject& indicatorData) override;

    void getIngestionSources() override;
    void createIngestionSource(const QJsonObject& sourceData) override;
    void updateIngestionSource(int id, const QJsonObject& sourceData) override;
    void deleteIngestionSource(int id) override;
    void testIngestionSource(int id) override;
    void syncIngestionSource(int id) override;
    void getIngestionLogs(int sourceId = 0, int limit = 20) override;
    void getIngestionStats() override;

    void generateReport(const QString& month, const QString& reportType) override;
    void getReportTasks(int limit = 10) override;
    void downloadReport(int taskId, const QString& savePath) override;
    void getAvailableMonths() override;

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

    // ==================== P1 新增 ====================
    void analyzeRootCause(const QString& indicatorCode,
                          const QString& period,
                          const QString& provinceCode = QString(),
                          int anomalyLevel = 0) override;
    void getTopics() override;
    void analyzeTopic(const QString& topicCode,
                      const QString& period,
                      const QString& provinceCode = QString()) override;
    void getReportTemplates() override;
    void createReportTemplate(const QJsonObject& data) override;
    void updateReportTemplate(int id, const QJsonObject& data) override;
    void deleteReportTemplate(int id) override;
    void generateFromTemplate(int templateId, const QString& month) override;
    void getIndicatorLineage(const QString& code) override;
    void addLineageRelation(const QString& code, const QString& upstreamCode,
                            const QString& relationType, const QString& description) override;
    void deleteLineageRelation(const QString& code, int relationId) override;
    void getIndicatorVersions(const QString& code) override;
    void createIndicatorVersion(const QString& code, const QString& changeReason) override;
    void uploadCsv(int sourceId, const QString& filePath) override;

private:
    // 通用延迟发射信号方法
    void emitDelayed(const QString& signalName, const QString& mockKey);
    void emitResponseDelayed(std::function<void()> emitter);

    int randomDelay() const;
};
