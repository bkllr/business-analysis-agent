#include "AdminPage.h"
#include "UserManageWidget.h"
#include "AuditLogWidget.h"
#include <QShowEvent>

AdminPage::AdminPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();
}

void AdminPage::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 标题栏 ----
    auto* titleBar = new QWidget(this);
    titleBar->setFixedHeight(48);
    titleBar->setObjectName("pageHeader");
    auto* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(24, 0, 24, 0);
    auto* titleLabel = new QLabel("⚙️ 系统管理", titleBar);
    titleLabel->setObjectName("pageTitle");
    tl->addWidget(titleLabel);
    tl->addStretch();
    mainLayout->addWidget(titleBar);

    // ---- Tab 区域 ----
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName("adminTab");

    // 用户管理 Tab
    m_userWidget = new UserManageWidget(m_apiClient, m_tabWidget);
    m_tabWidget->addTab(m_userWidget, "用户管理");

    // 审计日志 Tab
    m_auditWidget = new AuditLogWidget(m_apiClient, m_tabWidget);
    m_tabWidget->addTab(m_auditWidget, "审计日志");

    // 任务监控 Tab
    m_monitorWidget = new TaskMonitorWidget(m_apiClient, m_tabWidget);
    m_tabWidget->addTab(m_monitorWidget, "任务监控");

    // Tab 切换时加载数据（使用 widget 指针而非索引，因为部分 Tab 可能被隐藏）
    connect(m_tabWidget, &QTabWidget::currentChanged, this, [this](int index) {
        QWidget* current = m_tabWidget->widget(index);
        if (current == m_userWidget)      m_userWidget->loadUsers();
        else if (current == m_auditWidget)   m_auditWidget->loadLogs();
        else if (current == m_monitorWidget) m_monitorWidget->loadStatus();
    });

    // 外部 padding
    auto* tabWrapper = new QWidget(this);
    auto* wl = new QVBoxLayout(tabWrapper);
    wl->setContentsMargins(16, 12, 16, 12);
    wl->addWidget(m_tabWidget);
    mainLayout->addWidget(tabWrapper, 1);
}

void AdminPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        m_userWidget->loadUsers();
    }
}

void AdminPage::setCurrentUser(const UserModel& user)
{
    m_currentUser = user;
    using Role = Constants::Role;

    // platform_admin 可见全部 Tab
    // ops_admin 只能看审计日志 + 任务监控
    bool isPlatform = (user.role == Role::PlatformAdmin);

    // 隐藏不授权的 Tab（通过移除再添加来控制顺序）
    int userIdx = m_tabWidget->indexOf(m_userWidget);
    if (userIdx >= 0 && !isPlatform) {
        m_tabWidget->removeTab(userIdx);
    }

    // 默认选中第一个可见 Tab 并加载
    if (m_tabWidget->count() > 0) {
        QWidget* first = m_tabWidget->widget(0);
        if (first == m_userWidget)      m_userWidget->loadUsers();
        else if (first == m_auditWidget) m_auditWidget->loadLogs();
        else if (first == m_monitorWidget) m_monitorWidget->loadStatus();
    }
}
