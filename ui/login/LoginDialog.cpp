#include "LoginDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QKeyEvent>
#include <QFrame>

LoginDialog::LoginDialog(AuthManager* authManager, QWidget* parent)
    : QDialog(parent)
    , m_authManager(authManager)
{
    setWindowTitle("登录 - 经营分析智能体");
    setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    setFixedSize(420, 520);
    setObjectName("loginDialog");

    setupUi();

    connect(m_authManager, &AuthManager::loggedIn,   this, &LoginDialog::onLoggedIn);
    connect(m_authManager, &AuthManager::loginFailed, this, &LoginDialog::onLoginFailed);
}

void LoginDialog::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 顶部 Logo 区域 ----
    auto* logoArea = new QWidget(this);
    logoArea->setObjectName("loginLogoArea");
    logoArea->setFixedHeight(100);
    auto* logoLayout = new QVBoxLayout(logoArea);
    logoLayout->setContentsMargins(0, 12, 0, 8);
    logoLayout->setSpacing(4);
    logoLayout->setAlignment(Qt::AlignCenter);

    auto* logoTitle = new QLabel("📊 经营分析智能体", logoArea);
    logoTitle->setStyleSheet("color:#FFFFFF; font-size:20px; font-weight:bold;");
    logoTitle->setAlignment(Qt::AlignCenter);

    auto* logoSubtitle = new QLabel("Business Intelligence Agent", logoArea);
    logoSubtitle->setStyleSheet("color:#94A3B8; font-size:12px;");
    logoSubtitle->setAlignment(Qt::AlignCenter);

    logoLayout->addWidget(logoTitle);
    logoLayout->addWidget(logoSubtitle);
    mainLayout->addWidget(logoArea);

    // ---- 表单区域 ----
    auto* formWidget = new QWidget(this);
    formWidget->setObjectName("loginFormWidget");
    formWidget->setStyleSheet("#loginFormWidget { background-color: #FFFFFF; }");
    auto* formLayout = new QVBoxLayout(formWidget);
    formLayout->setContentsMargins(36, 24, 36, 20);
    formLayout->setSpacing(10);

    // 标题
    auto* formTitle = new QLabel("账号登录", formWidget);
    formTitle->setStyleSheet("font-size:18px; font-weight:bold; color:#1C2B4A;");
    formLayout->addWidget(formTitle);
    formLayout->addSpacing(4);

    // 用户名
    auto* userLabel = new QLabel("用户名", formWidget);
    userLabel->setStyleSheet("color:#606266; font-size:13px;");
    m_usernameEdit = new QLineEdit(formWidget);
    m_usernameEdit->setPlaceholderText("请输入用户名");
    m_usernameEdit->setFixedHeight(38);
    m_usernameEdit->setObjectName("loginInput");

    // 密码
    auto* pwdLabel = new QLabel("密码", formWidget);
    pwdLabel->setStyleSheet("color:#606266; font-size:13px;");
    m_passwordEdit = new QLineEdit(formWidget);
    m_passwordEdit->setPlaceholderText("请输入密码");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setFixedHeight(38);
    m_passwordEdit->setObjectName("loginInput");

    // 按回车触发登录
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginDialog::onLoginClicked);
    connect(m_usernameEdit, &QLineEdit::returnPressed, [this]() {
        m_passwordEdit->setFocus();
    });

    // 错误提示 — 固定高度，隐藏时折叠
    m_errorLabel = new QLabel("", formWidget);
    m_errorLabel->setStyleSheet("color:#EF4444; font-size:12px; padding: 0;");
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setFixedHeight(0);

    // 加载中提示 — 固定高度
    m_loadingLabel = new QLabel("", formWidget);
    m_loadingLabel->setStyleSheet("color:#2563EB; font-size:12px;");
    m_loadingLabel->setFixedHeight(0);

    // 登录按钮
    m_loginBtn = new QPushButton("登 录", formWidget);
    m_loginBtn->setFixedHeight(42);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    m_loginBtn->setStyleSheet("QPushButton { background-color:#2563EB; color:#FFFFFF; "
                               "border-radius:6px; font-size:15px; font-weight:bold; }"
                               "QPushButton:hover { background-color:#1D4ED8; }"
                               "QPushButton:disabled { background-color:#B0BAC5; }");
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);

    // 分隔线
    auto* separator = new QFrame(formWidget);
    separator->setFrameShape(QFrame::HLine);
    separator->setFixedHeight(1);
    separator->setStyleSheet("QFrame { background-color: #E4E7ED; border: none; }");

    // SSO 按钮（禁用，预留）
    m_ssoBtn = new QPushButton("企业OA单点登录（即将支持）", formWidget);
    m_ssoBtn->setEnabled(false);
    m_ssoBtn->setFocusPolicy(Qt::NoFocus);
    m_ssoBtn->setFixedHeight(34);
    m_ssoBtn->setStyleSheet("QPushButton { background-color:#F5F7FA; color:#909399; "
                             "border: 1px solid #E4E7ED; border-radius:6px; font-size:12px; }"
                             "QPushButton:disabled { background-color:#F5F7FA; color:#C0C4CC; "
                             "border: 1px solid #EBEEF5; }");

    formLayout->addWidget(userLabel);
    formLayout->addWidget(m_usernameEdit);
    formLayout->addSpacing(4);
    formLayout->addWidget(pwdLabel);
    formLayout->addWidget(m_passwordEdit);
    formLayout->addWidget(m_errorLabel);
    formLayout->addWidget(m_loadingLabel);
    formLayout->addSpacing(6);
    formLayout->addWidget(m_loginBtn);
    formLayout->addSpacing(8);
    formLayout->addWidget(separator);
    formLayout->addSpacing(4);
    formLayout->addWidget(m_ssoBtn);
    formLayout->addStretch();

    // 版权声明
    auto* copyrightLabel = new QLabel("© 2026 经营分析平台", formWidget);
    copyrightLabel->setStyleSheet("color:#C0C4CC; font-size:11px;");
    copyrightLabel->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(copyrightLabel);

    mainLayout->addWidget(formWidget);
}

void LoginDialog::onLoginClicked()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();

    m_errorLabel->setFixedHeight(0);

    if (username.isEmpty()) {
        m_errorLabel->setText("请输入用户名");
        m_errorLabel->setFixedHeight(20);
        m_usernameEdit->setFocus();
        return;
    }
    if (password.isEmpty()) {
        m_errorLabel->setText("请输入密码");
        m_errorLabel->setFixedHeight(20);
        m_passwordEdit->setFocus();
        return;
    }

    setLoading(true);
    m_authManager->login(username, password);
}

void LoginDialog::onLoggedIn(const UserModel&)
{
    setLoading(false);
    accept();
}

void LoginDialog::onLoginFailed(const QString& reason)
{
    setLoading(false);
    m_errorLabel->setText("登录失败：" + reason);
    m_errorLabel->setFixedHeight(36);
    m_passwordEdit->setFocus();
    m_passwordEdit->selectAll();
}

void LoginDialog::setLoading(bool loading)
{
    m_loginBtn->setEnabled(!loading);
    m_usernameEdit->setEnabled(!loading);
    m_passwordEdit->setEnabled(!loading);
    if (loading) {
        m_loadingLabel->setText("登录中，请稍候...");
        m_loadingLabel->setFixedHeight(20);
    } else {
        m_loadingLabel->setText("");
        m_loadingLabel->setFixedHeight(0);
    }
}
