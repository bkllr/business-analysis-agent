#pragma once
#include <QObject>
#include "UserModel.h"
#include "../network/IApiClient.h"

// ============================================================
// AuthManager - 登录/登出/Token 管理
// ============================================================
class AuthManager : public QObject
{
    Q_OBJECT
public:
    explicit AuthManager(IApiClient* apiClient, QObject* parent = nullptr);
    ~AuthManager() override = default;

    // 登录（用户名+密码）
    void login(const QString& username, const QString& password);

    // 登出
    void logout();

    // 是否已登录
    bool isLoggedIn() const;

    // 获取当前用户
    const UserModel& currentUser() const;

    // 获取当前 Token
    QString currentToken() const;

signals:
    void loggedIn(const UserModel& user);
    void loggedOut();
    void loginFailed(const QString& reason);
    void tokenRefreshed(const QString& newToken);

private slots:
    void onLoginFinished(const ApiResponse& response);
    void onRefreshTokenFinished(const ApiResponse& response);

private:
    IApiClient*  m_apiClient;
    UserModel    m_currentUser;
    bool         m_loggedIn = false;
};
