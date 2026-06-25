#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/models/IngestionSource.h"
#include "../../core/models/IngestionTaskLog.h"

// ============================================================
// QualityCheckWidget - 数据质量检验结果展示
// ============================================================
class QualityCheckWidget : public QWidget
{
    Q_OBJECT
public:
    explicit QualityCheckWidget(QWidget* parent = nullptr);
    void setLogs(const QList<IngestionTaskLog>& logs);
    void clear();

private:
    QTableWidget* m_table = nullptr;
};

// ============================================================
// IngestionPage - 数据接入管理页面
// 数据源列表 + 操作按钮 + 日志列表
// ============================================================
class IngestionPage : public QWidget
{
    Q_OBJECT
public:
    explicit IngestionPage(IApiClient* apiClient, QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onAddSourceClicked();
    void onEditSourceClicked();
    void onDeleteSourceClicked();
    void onTestSourceClicked();
    void onSyncSourceClicked();
    void onRefreshStatsClicked();
    void onSourceSelectionChanged();
    void onIngestionSourcesFinished(const ApiResponse& response);
    void onIngestionLogsFinished(const ApiResponse& response);
    void onIngestionStatsFinished(const ApiResponse& response);
    void onCreateSourceFinished(const ApiResponse& response);
    void onUpdateSourceFinished(const ApiResponse& response);
    void onDeleteSourceFinished(const ApiResponse& response);
    void onTestSourceFinished(const ApiResponse& response);
    void onSyncSourceFinished(const ApiResponse& response);

    // P1-5: CSV 上传
    void onUploadCsvClicked();
    void onUploadCsvFinished(const ApiResponse& response);

private:
    void setupUi();
    void loadSources();
    void loadLogs(int sourceId = 0);
    void loadStats();
    void populateSourceTable(const QList<IngestionSource>& sources);
    void updateStatsCards(const QJsonObject& stats);
    int  selectedSourceId() const;
    IngestionSource selectedSource() const;

    IApiClient*         m_apiClient;

    // 统计卡片
    QLabel*             m_statSourcesActive = nullptr;
    QLabel*             m_statTasksSuccess  = nullptr;
    QLabel*             m_statTasksFailed   = nullptr;
    QLabel*             m_statTotalRecords  = nullptr;
    QPushButton*        m_refreshStatsBtn   = nullptr;

    QTableWidget*       m_sourceTable   = nullptr;
    QTableWidget*       m_logTable      = nullptr;
    QualityCheckWidget* m_qualityWidget = nullptr;
    QPushButton*        m_addBtn        = nullptr;
    QPushButton*        m_editBtn       = nullptr;
    QPushButton*        m_deleteBtn     = nullptr;
    QPushButton*        m_testBtn       = nullptr;
    QPushButton*        m_syncBtn       = nullptr;

    // P1-5: CSV 上传
    QPushButton*        m_uploadCsvBtn  = nullptr;
    QLabel*             m_statusLabel   = nullptr;

    QList<IngestionSource> m_sources;
    bool                   m_dataLoaded = false;
};
