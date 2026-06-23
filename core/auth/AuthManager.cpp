#include "AuthManager.h"
#include "TokenStorage.h"
#include "../network/ApiClient.h"
#include <QDateTime>

AuthManager::AuthManager(IApiClient* apiClient, QObject* parent)
    : QObject(parent)
    , m_apiClient(apiClient)
{
    connect(m_apiClient, &IApiClient::loginFinished,
            this, &AuthManager::onLoginFinished);
    connect(m_apiClient, &IApiClient::refreshTokenFinished,
            this, &AuthManager::onRefreshTokenFinished);
}

void AuthManager::login(const QString& username, const QString& password)
{
    m_apiClient->login(username, password);
}

void AuthManager::logout()
{
    TokenStorage::instance()->clearToken();
    m_loggedIn    = false;
    m_currentUser = UserModel();
    emit loggedOut();
}

bool AuthManager::isLoggedIn() const
{
    return m_loggedIn;
}

const UserModel& AuthManager::currentUser() const
{
    return m_currentUser;
}

QString AuthManager::currentToken() const
{
    return TokenStorage::instance()->loadToken();
}

void AuthManager::onLoginFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        emit loginFailed(response.errorDescription());
        return;
    }

    // 解析 token 和 user
    QString   token    = response.data.value("token").toString();
    QString   expStr   = response.data.value("expires_at").toString();
    QJsonObject userObj = response.data.value("user").toObject();

    if (token.isEmpty()) {
        emit loginFailed("服务器返回的Token为空");
        return;
    }

    // 解析过期时间
    QDateTime expiry;
    if (!expStr.isEmpty()) {
        expiry = QDateTime::fromString(expStr, Qt::ISODate);
        if (!expiry.isValid()) {
            expiry = QDateTime::fromString(expStr, "yyyy-MM-ddTHH:mm:ss");
        }
    }

    // 保存 Token
    TokenStorage::instance()->saveToken(token, expiry);

    // 保存 refresh_token（如果有）
    QString refreshToken = response.data.value("refresh_token").toString();
    if (!refreshToken.isEmpty()) {
        TokenStorage::instance()->saveRefreshToken(refreshToken);
    }

    // 设置 ApiClient 的 Token
    if (auto* realClient = qobject_cast<ApiClient*>(m_apiClient)) {
        realClient->setToken(token);
    }

    // 解析用户信息
    m_currentUser = UserModel::fromJson(userObj);
    m_loggedIn    = true;

    emit loggedIn(m_currentUser);
}

void AuthManager::onRefreshTokenFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) return;

    QString newToken = response.data.value("token").toString();
    if (newToken.isEmpty()) return;

    QString expStr = response.data.value("expires_at").toString();
    QDateTime expiry;
    if (!expStr.isEmpty()) {
        expiry = QDateTime::fromString(expStr, Qt::ISODate);
    }

    TokenStorage::instance()->saveToken(newToken, expiry);

    if (auto* realClient = qobject_cast<ApiClient*>(m_apiClient)) {
        realClient->setToken(newToken);
    }

    emit tokenRefreshed(newToken);
}
