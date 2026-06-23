#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QDateEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QTimer>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/models/AuditLog.h"

// ============================================================
// AuditLogWidget - 审计日志子面板
// 时间范围筛选 + 操作日志列表
// ============================================================
class AuditLogWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AuditLogWidget(IApiClient* apiClient, QWidget* parent = nullptr);

    void loadLogs();

private slots:
    void onQueryClicked();
    void onAuditLogsFinished(const ApiResponse& response);

private:
    void setupUi();
    void populateTable(const QList<AuditLog>& logs);

    IApiClient*   m_apiClient;
    QDateEdit*    m_startDate  = nullptr;
    QDateEdit*    m_endDate    = nullptr;
    QComboBox*    m_userFilter = nullptr;
    QTableWidget* m_table      = nullptr;
    QLabel*       m_countLabel = nullptr;
};

// ============================================================
// TaskMonitorWidget - 任务监控子面板
// ============================================================
class TaskMonitorWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TaskMonitorWidget(IApiClient* apiClient, QWidget* parent = nullptr);

    void loadStatus();

private slots:
    void onTaskStatusFinished(const ApiResponse& response);

private:
    void setupUi();

    IApiClient*   m_apiClient;
    QTableWidget* m_table     = nullptr;
    QTimer*       m_timer     = nullptr;
    QLabel*       m_statusLabel = nullptr;
};
