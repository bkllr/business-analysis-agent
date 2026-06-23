#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QMessageBox>

// 核心基础设施
#include "config/AppConfig.h"
#include "network/IApiClient.h"
#include "network/ApiClient.h"
#include "auth/AuthManager.h"

// Mock层
#include "../mock/MockApiClient.h"

// UI层
#include "../ui/login/LoginDialog.h"
#include "../ui/mainwindow/MainWindow.h"

// ============================================================
// 加载全局 QSS 样式表
// ============================================================
static void loadStyleSheet(QApplication& app)
{
    QFile f(":/app/qss/light.qss");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(f.readAll()));
        f.close();
    }
}

// ============================================================
// main 入口
// ============================================================
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // 初始化静态库中的 Qt 资源（mock 是静态库，资源不会自动注册）
    Q_INIT_RESOURCE(mock_resources);

    // ---------- 应用基础信息 ----------
    app.setApplicationName("BusinessAnalysisAgent");
    app.setOrganizationName("Telecom");
    app.setOrganizationDomain("telecom.cn");
    app.setApplicationVersion("1.0.0");

    // ---------- 字体 ----------
    QFontDatabase::addApplicationFont(":/fonts/NotoSansSC-Regular.ttf");
    QFont defaultFont("Microsoft YaHei", 9);
    defaultFont.setStyleHint(QFont::SansSerif);
    app.setFont(defaultFont);

    // ---------- 加载配置 ----------
    AppConfig* config = AppConfig::instance();
    config->load();
    config->initFromArgs(app.arguments());

    // ---------- 样式 ----------
    loadStyleSheet(app);

    // ---------- 创建 API 客户端 ----------
    IApiClient* apiClient = nullptr;
    if (config->useMock()) {
        apiClient = new MockApiClient(&app);
        qDebug() << "[main] 使用 Mock 数据模式";
    } else {
        auto* realClient = new ApiClient(config->baseUrl(), &app);
        apiClient = realClient;
        qDebug() << "[main] 使用真实 API 模式，服务端：" << config->baseUrl();
    }

    // ---------- 认证管理器 ----------
    auto* authManager = new AuthManager(apiClient, &app);

    // ---------- 主窗口 ----------
    auto* mainWindow = new MainWindow(apiClient, authManager);

    // ---------- 登录对话框 ----------
    auto* loginDialog = new LoginDialog(authManager);

    // 登录成功后：更新主窗口用户信息 → 显示主窗口
    QObject::connect(authManager, &AuthManager::loggedIn,
                     [mainWindow, loginDialog](const UserModel& user) {
        mainWindow->setCurrentUser(user);
        mainWindow->show();
        loginDialog->close();
    });

    // 登出后：隐藏主窗口 → 重新显示登录对话框
    QObject::connect(authManager, &AuthManager::loggedOut,
                     [mainWindow, loginDialog]() {
        mainWindow->hide();
        loginDialog->show();
    });

    // ---------- 启动登录对话框 ----------
    loginDialog->show();

    int ret = app.exec();

    // 清理
    delete loginDialog;
    delete mainWindow;

    return ret;
}
