#pragma once
#include <QMainWindow>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include "../../core/auth/UserModel.h"
#include "../../core/network/IApiClient.h"
#include "../../core/auth/AuthManager.h"

// ============================================================
// MainWindow - 主窗口（登录后显示）
// 左侧导航栏 + 右侧 QStackedWidget 内容区
// ============================================================
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(IApiClient* apiClient,
                        AuthManager* authManager,
                        QWidget* parent = nullptr);
    ~MainWindow() override = default;

    // 设置当前用户（登录后调用）
    void setCurrentUser(const UserModel& user);

private slots:
    void onNavItemChanged(int index);
    void onLogoutClicked();

private:
    void setupUi();
    void setupNavItems();
    void setupPages();
    void applyPermissions();

    // 根据 pageId 返回 stackedWidget 的索引
    int pageIndex(const QString& pageId) const;

    IApiClient*      m_apiClient;
    AuthManager*     m_authManager;
    UserModel        m_currentUser;

    // UI 组件
    QWidget*         m_sidebar;
    QListWidget*     m_navList;
    QStackedWidget*  m_stackedWidget;
    QWidget*         m_topBar;
    QLabel*          m_titleLabel;
    QLabel*          m_userInfoLabel;
    QPushButton*     m_logoutBtn;

    // 页面指针（延迟初始化）
    QWidget*         m_dashboardPage    = nullptr;
    QWidget*         m_chatPage         = nullptr;
    QWidget*         m_analysisPage     = nullptr;
    QWidget*         m_indicatorPage    = nullptr;
    QWidget*         m_ingestionPage    = nullptr;
    QWidget*         m_reportPage       = nullptr;
    QWidget*         m_adminPage        = nullptr;

    // 导航条目与页面映射（displayName, pageId, minRole）
    struct NavItem {
        QString displayName;
        QString pageId;
        // 哪些角色可见（空=全部可见）
        QList<Constants::Role> visibleRoles;
    };
    QList<NavItem>   m_navItems;
    QList<int>       m_visibleNavIndices; // 当前用户可见的导航条目索引
};
