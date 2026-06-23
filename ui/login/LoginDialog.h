#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include "../../core/auth/AuthManager.h"

// ============================================================
// LoginDialog - 登录对话框
// ============================================================
class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(AuthManager* authManager, QWidget* parent = nullptr);
    ~LoginDialog() override = default;

private slots:
    void onLoginClicked();
    void onLoggedIn(const UserModel& user);
    void onLoginFailed(const QString& reason);

private:
    void setupUi();
    void setLoading(bool loading);

    AuthManager* m_authManager;

    QLineEdit*   m_usernameEdit;
    QLineEdit*   m_passwordEdit;
    QPushButton* m_loginBtn;
    QPushButton* m_ssoBtn;
    QLabel*      m_errorLabel;
    QLabel*      m_loadingLabel;
};
