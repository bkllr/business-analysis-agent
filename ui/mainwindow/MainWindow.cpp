#include "MainWindow.h"
#include "../dashboard/DashboardPage.h"
#include "../chat/ChatPage.h"
#include "../analysis/AnalysisPage.h"
#include "../indicator/IndicatorPage.h"
#include "../ingestion/IngestionPage.h"
#include "../report/ReportPage.h"
#include "../admin/AdminPage.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QFrame>
#include <QMessageBox>

MainWindow::MainWindow(IApiClient* apiClient,
                       AuthManager* authManager,
                       QWidget* parent)
    : QMainWindow(parent)
    , m_apiClient(apiClient)
    , m_authManager(authManager)
{
    setMinimumSize(1200, 750);
    setWindowTitle("经营分析智能体");
    setupUi();
    setupNavItems();
    setupPages();
}

void MainWindow::setupUi()
{
    // ---- 顶部栏 ----
    m_topBar = new QWidget(this);
    m_topBar->setObjectName("topBar");
    m_topBar->setFixedHeight(48);

    m_titleLabel = new QLabel("经营分析智能体", m_topBar);
    m_titleLabel->setObjectName("titleLabel");

    m_userInfoLabel = new QLabel("", m_topBar);
    m_userInfoLabel->setObjectName("userInfoLabel");
    m_userInfoLabel->setAlignment(Qt::AlignVCenter | Qt::AlignRight);

    m_logoutBtn = new QPushButton("退出登录", m_topBar);
    m_logoutBtn->setObjectName("btnSecondary");
    m_logoutBtn->setFixedHeight(26);
    m_logoutBtn->setMinimumWidth(80);
    m_logoutBtn->setStyleSheet("QPushButton#btnSecondary { font-size:12px; padding:2px 10px; }");
    connect(m_logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);

    auto* topLayout = new QHBoxLayout(m_topBar);
    topLayout->setContentsMargins(16, 0, 16, 0);
    topLayout->addWidget(m_titleLabel);
    topLayout->addStretch();
    topLayout->addWidget(m_userInfoLabel);
    topLayout->addSpacing(12);
    topLayout->addWidget(m_logoutBtn);

    // ---- 左侧导航栏 ----
    m_sidebar = new QWidget(this);
    m_sidebar->setObjectName("navSidebar");
    m_sidebar->setFixedWidth(200);

    m_navList = new QListWidget(m_sidebar);
    m_navList->setObjectName("navList");
    m_navList->setIconSize(QSize(18, 18));

    auto* sidebarLayout = new QVBoxLayout(m_sidebar);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);

    // LOGO 区域
    auto* logoLabel = new QLabel("  📊 经营分析", m_sidebar);
    logoLabel->setObjectName("navLogo");
    logoLabel->setFixedHeight(48);
    sidebarLayout->addWidget(logoLabel);
    sidebarLayout->addWidget(m_navList, 1);  // 导航列表填满剩余空间

    // ---- 右侧内容 StackedWidget ----
    m_stackedWidget = new QStackedWidget(this);
    m_stackedWidget->setObjectName("contentArea");

    // ---- 主布局 ----
    auto* centralWidget = new QWidget(this);
    auto* mainLayout    = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    mainLayout->addWidget(m_topBar);

    auto* bodyWidget = new QWidget();
    auto* bodyLayout = new QHBoxLayout(bodyWidget);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);
    bodyLayout->addWidget(m_sidebar);
    bodyLayout->addWidget(m_stackedWidget);
    mainLayout->addWidget(bodyWidget);

    setCentralWidget(centralWidget);

    connect(m_navList, &QListWidget::currentRowChanged,
            this, &MainWindow::onNavItemChanged);
}

void MainWindow::setupNavItems()
{
    using Role = Constants::Role;

    // 全部可见
    QList<Role> all = {};
    // 仅集团+指标+平台管理员
    QList<Role> indicatorRoles = {Role::GroupAdmin, Role::IndicatorAdmin, Role::PlatformAdmin};
    // 仅平台+运维
    QList<Role> sysRoles = {Role::PlatformAdmin, Role::OpsAdmin};
    // 所有业务角色（非运维）
    QList<Role> bizRoles = {Role::GroupAdmin, Role::IndicatorAdmin, Role::PlatformAdmin,
                            Role::ProvinceBiz, Role::CityBiz};

    m_navItems = {
        {"🏠  首页概览",   "dashboard",  all},
        {"💬  智能问数",   "chat",       all},
        {"📈  智能分析",   "analysis",   all},
        {"📋  指标管理",   "indicator",  indicatorRoles},
        {"🔌  数据接入",   "ingestion",  sysRoles},
        {"📄  报告生成",   "report",     bizRoles},
        {"⚙️  系统管理",   "admin",      sysRoles},
    };
}

void MainWindow::setupPages()
{
    // 创建所有页面并加入 StackedWidget
    m_dashboardPage = new DashboardPage(m_apiClient, this);
    m_chatPage      = new ChatPage(m_apiClient, this);
    m_analysisPage  = new AnalysisPage(m_apiClient, this);
    m_indicatorPage = new IndicatorPage(m_apiClient, this);
    m_ingestionPage = new IngestionPage(m_apiClient, this);
    m_reportPage    = new ReportPage(m_apiClient, this);
    m_adminPage     = new AdminPage(m_apiClient, this);

    m_stackedWidget->addWidget(m_dashboardPage);   // index 0
    m_stackedWidget->addWidget(m_chatPage);        // index 1
    m_stackedWidget->addWidget(m_analysisPage);    // index 2
    m_stackedWidget->addWidget(m_indicatorPage);   // index 3
    m_stackedWidget->addWidget(m_ingestionPage);   // index 4
    m_stackedWidget->addWidget(m_reportPage);      // index 5
    m_stackedWidget->addWidget(m_adminPage);       // index 6
}

void MainWindow::setCurrentUser(const UserModel& user)
{
    m_currentUser = user;
    m_userInfoLabel->setText(QString("%1 (%2)").arg(user.displayName, user.roleDisplayName()));
    applyPermissions();

    // 设置各页面权限
    static_cast<ChatPage*>(m_chatPage)->resetConversation();
    static_cast<AdminPage*>(m_adminPage)->setCurrentUser(user);

    // 默认跳转到首页
    if (!m_navList->currentItem() && m_navList->count() > 0) {
        m_navList->setCurrentRow(0);
    }
}

void MainWindow::applyPermissions()
{
    m_navList->clear();
    m_visibleNavIndices.clear();

    for (int i = 0; i < m_navItems.size(); ++i) {
        const auto& item = m_navItems[i];
        bool visible = item.visibleRoles.isEmpty();
        if (!visible) {
            for (const auto& role : item.visibleRoles) {
                if (m_currentUser.role == role) { visible = true; break; }
            }
        }
        if (visible) {
            m_navList->addItem(item.displayName);
            m_visibleNavIndices.append(i);
        }
    }

    if (m_navList->count() > 0) {
        m_navList->setCurrentRow(0);
    }
}

void MainWindow::onNavItemChanged(int row)
{
    if (row < 0 || row >= m_visibleNavIndices.size()) return;
    int navIdx = m_visibleNavIndices[row];
    if (navIdx >= m_navItems.size()) return;

    const QString& pageId = m_navItems[navIdx].pageId;

    // pageId → stackedWidget 索引映射
    static const QMap<QString, int> pageIdxMap = {
        {"dashboard", 0}, {"chat",      1}, {"analysis",  2},
        {"indicator", 3}, {"ingestion", 4}, {"report",    5},
        {"admin",     6}
    };
    int stackIdx = pageIdxMap.value(pageId, 0);
    m_stackedWidget->setCurrentIndex(stackIdx);
}

void MainWindow::onLogoutClicked()
{
    auto ret = QMessageBox::question(this, "退出登录",
                                     "确认要退出登录吗？",
                                     QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        m_authManager->logout();
        hide();
    }
}

int MainWindow::pageIndex(const QString& pageId) const
{
    for (int i = 0; i < m_navItems.size(); ++i) {
        if (m_navItems[i].pageId == pageId) return i;
    }
    return 0;
}
