#pragma once
#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include "../../core/network/IApiClient.h"
#include "../../core/auth/UserModel.h"

class UserManageWidget;
class AuditLogWidget;
class TaskMonitorWidget;

// ============================================================
// AdminPage - 系统管理页面
// TabWidget：用户管理 / 审计日志 / 任务监控
// ============================================================
class AdminPage : public QWidget
{
    Q_OBJECT
public:
    explicit AdminPage(IApiClient* apiClient, QWidget* parent = nullptr);

    void setCurrentUser(const UserModel& user);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void setupUi();

    IApiClient*          m_apiClient;
    UserModel            m_currentUser;

    QTabWidget*          m_tabWidget      = nullptr;
    UserManageWidget*    m_userWidget     = nullptr;
    AuditLogWidget*      m_auditWidget    = nullptr;
    TaskMonitorWidget*   m_monitorWidget  = nullptr;
    bool                 m_dataLoaded     = false;
};
