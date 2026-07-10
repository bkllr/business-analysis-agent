#pragma once
#include <QObject>
#include <QString>
#include <QList>
#include <QPair>
#include "ApiResponse.h"

// ============================================================
// IApiClient - 网络层纯虚接口
// 所有业务代码仅依赖此接口，不直接依赖 ApiClient 或 MockApiClient
// 通过信号槽模式实现异步回调
// ============================================================
class IApiClient : public QObject
{
    Q_OBJECT
public:
    explicit IApiClient(QObject* parent = nullptr) : QObject(parent) {}
    ~IApiClient() override = default;

    // --------------------------------------------------------
    // 认证
    // --------------------------------------------------------
    virtual void login(const QString& username, const QString& password) = 0;
    virtual void refreshToken(const QString& refreshToken) = 0;

    // --------------------------------------------------------
    // 智能问数
    // context: QPair<用户问题, 回答摘要>
    // --------------------------------------------------------
    virtual void naturalQuery(const QString& queryText,
                              const QString& sessionId,
                              const QList<QPair<QString, QString>>& contextRounds) = 0;

    // --------------------------------------------------------
    // 智能分析
    // analysisType: "yoy" | "mom" | "trend" | "ranking" | "anomaly"
    // --------------------------------------------------------
    virtual void analyze(const QString& indicatorCode,
                         const QString& analysisType,
                         const QString& period,
                         const QString& provinceCode = QString(),
                         const QString& cityCode = QString()) = 0;
    virtual void forecast(const QString& indicatorCode,
                          const QString& period,
                          const QString& provinceCode = QString(),
                          const QString& cityCode = QString()) = 0;

    // P1-1: 根因关联分析
    virtual void analyzeRootCause(const QString& indicatorCode,
                                   const QString& period,
                                   const QString& provinceCode = QString(),
                                   int topN = 5) = 0;

    // P1-2: 专题分析
    virtual void getTopics() = 0;
    virtual void analyzeTopic(const QString& topicCode,
                               const QString& period,
                               const QString& provinceCode = QString()) = 0;

    // --------------------------------------------------------
    // 指标管理
    // --------------------------------------------------------
    virtual void getIndicators(const QString& categoryCode = QString(),
                               const QString& search = QString()) = 0;
    virtual void getIndicatorCategories() = 0;
    virtual void getIndicatorCatalog(const QString& search = QString()) = 0;
    virtual void createIndicator(const QJsonObject& indicatorData) = 0;
    virtual void updateIndicator(const QString& code, const QJsonObject& indicatorData) = 0;

    // P1-4: 指标血缘与版本
    virtual void getIndicatorLineage(const QString& code) = 0;
    virtual void addLineageRelation(const QString& code, const QString& upstreamCode,
                                     const QString& relationType = "derived",
                                     const QString& description = "") = 0;
    virtual void deleteLineageRelation(const QString& code, int relationId) = 0;
    virtual void getIndicatorVersions(const QString& code) = 0;
    virtual void createIndicatorVersion(const QString& code, const QString& changeReason) = 0;

    // --------------------------------------------------------
    // 数据接入
    // --------------------------------------------------------
    virtual void getIngestionSources() = 0;
    virtual void createIngestionSource(const QJsonObject& sourceData) = 0;
    virtual void updateIngestionSource(int id, const QJsonObject& sourceData) = 0;
    virtual void deleteIngestionSource(int id) = 0;
    virtual void testIngestionSource(int id) = 0;
    virtual void syncIngestionSource(int id) = 0;
    virtual void getIngestionLogs(int sourceId = 0, int limit = 20) = 0;
    virtual void getIngestionStats() = 0;

    // P1-5: CSV 文件上传
    virtual void uploadCsv(int sourceId, const QString& filePath) = 0;

    // --------------------------------------------------------
    // 报告生成
    // --------------------------------------------------------
    virtual void generateReport(const QString& month, const QString& reportType) = 0;
    virtual void getReportTasks(int limit = 10) = 0;
    virtual void downloadReport(int taskId, const QString& savePath) = 0;
    virtual void getAvailableMonths() = 0;

    // P1-3: 报告模板管理
    virtual void getReportTemplates() = 0;
    virtual void createReportTemplate(const QJsonObject& data) = 0;
    virtual void updateReportTemplate(int id, const QJsonObject& data) = 0;
    virtual void deleteReportTemplate(int id) = 0;
    virtual void generateFromTemplate(int templateId, const QString& month) = 0;

    // --------------------------------------------------------
    // 系统管理
    // --------------------------------------------------------
    virtual void getUsers(const QString& role = QString(),
                          const QString& search = QString()) = 0;
    virtual void updateUserRole(int userId, const QString& role) = 0;
    virtual void updateUserGeo(int userId,
                               const QStringList& provinceCodes,
                               const QStringList& cityCodes) = 0;
    virtual void getAuditLogs(const QString& startDate = QString(),
                              const QString& endDate = QString(),
                              int limit = 50,
                              const QString& userId = QString()) = 0;
    virtual void getTaskStatus() = 0;

signals:
    // 认证信号
    void loginFinished(const ApiResponse& response);
    void refreshTokenFinished(const ApiResponse& response);

    // 问数信号
    void naturalQueryFinished(const ApiResponse& response);

    // 分析信号
    void analyzeFinished(const ApiResponse& response);
    void forecastFinished(const ApiResponse& response);
    void rootCauseFinished(const ApiResponse& response);
    void topicAnalysisFinished(const ApiResponse& response);

    // 指标管理信号
    void indicatorsFinished(const ApiResponse& response);
    void indicatorCategoriesFinished(const ApiResponse& response);
    void indicatorCatalogFinished(const ApiResponse& response);
    void createIndicatorFinished(const ApiResponse& response);
    void updateIndicatorFinished(const ApiResponse& response);

    // 数据接入信号
    void ingestionSourcesFinished(const ApiResponse& response);
    void createIngestionSourceFinished(const ApiResponse& response);
    void updateIngestionSourceFinished(const ApiResponse& response);
    void deleteIngestionSourceFinished(const ApiResponse& response);
    void testIngestionSourceFinished(const ApiResponse& response);
    void syncIngestionSourceFinished(const ApiResponse& response);
    void ingestionLogsFinished(const ApiResponse& response);
    void ingestionStatsFinished(const ApiResponse& response);

    // 报告信号
    void reportGenerateFinished(const ApiResponse& response);
    void reportTasksFinished(const ApiResponse& response);
    void downloadReportFinished(bool success, const QString& filePath, const QString& errorMsg);
    void availableMonthsFinished(const ApiResponse& response);

    // P1-3: 报告模板信号
    void reportTemplatesFinished(const ApiResponse& response);
    void reportTemplateActionFinished(const ApiResponse& response);
    void generateFromTemplateFinished(const ApiResponse& response);

    // P1-4: 指标血缘版本信号
    void indicatorLineageFinished(const ApiResponse& response);
    void lineageActionFinished(const ApiResponse& response);
    void indicatorVersionsFinished(const ApiResponse& response);
    void createVersionFinished(const ApiResponse& response);

    // P1-5: CSV 上传信号
    void uploadCsvFinished(const ApiResponse& response);

    // 系统管理信号
    void usersFinished(const ApiResponse& response);
    void updateUserRoleFinished(const ApiResponse& response);
    void updateUserGeoFinished(const ApiResponse& response);
    void auditLogsFinished(const ApiResponse& response);
    void taskStatusFinished(const ApiResponse& response);

    // 通用错误信号（网络层错误）
    void errorOccurred(const QString& errorMessage);
};
