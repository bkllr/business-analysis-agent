#pragma once
#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/models/ReportTask.h"

// ============================================================
// ReportPage - 报告生成页面
// 月份选择 + 类型 + 一键生成 + 历史报告列表
// ============================================================
class ReportPage : public QWidget
{
    Q_OBJECT
public:
    explicit ReportPage(IApiClient* apiClient, QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onGenerateClicked();
    void onRefreshClicked();
    void onDownloadClicked(int taskId, const QString& reportType);
    void onReportGenerateFinished(const ApiResponse& response);
    void onReportTasksFinished(const ApiResponse& response);
    void onDownloadFinished(bool success, const QString& filePath, const QString& errorMsg);
    void onAvailableMonthsFinished(const ApiResponse& response);

private:
    void setupUi();
    void loadTasks();
    void loadMonths();
    void populateTable(const QList<ReportTask>& tasks);
    void setGenerating(bool generating);

    IApiClient*   m_apiClient;

    QComboBox*    m_monthCombo   = nullptr;
    QComboBox*    m_typeCombo    = nullptr;
    QPushButton*  m_generateBtn  = nullptr;
    QPushButton*  m_refreshBtn   = nullptr;
    QLabel*       m_statusLabel  = nullptr;
    QTableWidget* m_taskTable    = nullptr;
    bool          m_generating   = false;
    bool          m_dataLoaded   = false;
};
