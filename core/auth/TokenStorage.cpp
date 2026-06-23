#include "TokenStorage.h"
#include <QSettings>

TokenStorage* TokenStorage::s_instance = nullptr;
const QString TokenStorage::KEY_TOKEN   = "auth/jwt_token";
const QString TokenStorage::KEY_REFRESH = "auth/refresh_token";
const QString TokenStorage::KEY_EXPIRY  = "auth/token_expiry";

TokenStorage* TokenStorage::instance()
{
    if (!s_instance) s_instance = new TokenStorage();
    return s_instance;
}

void TokenStorage::saveToken(const QString& token, const QDateTime& expiresAt)
{
    QSettings settings("BusinessAnalysisAgent", "auth");
    settings.setValue(KEY_TOKEN, token);
    if (expiresAt.isValid()) {
        settings.setValue(KEY_EXPIRY, expiresAt.toString(Qt::ISODate));
    }
}

void TokenStorage::saveRefreshToken(const QString& refreshToken)
{
    QSettings settings("BusinessAnalysisAgent", "auth");
    settings.setValue(KEY_REFRESH, refreshToken);
}

QString TokenStorage::loadToken() const
{
    QSettings settings("BusinessAnalysisAgent", "auth");
    return settings.value(KEY_TOKEN).toString();
}

QString TokenStorage::loadRefreshToken() const
{
    QSettings settings("BusinessAnalysisAgent", "auth");
    return settings.value(KEY_REFRESH).toString();
}

QDateTime TokenStorage::loadExpiry() const
{
    QSettings settings("BusinessAnalysisAgent", "auth");
    QString s = settings.value(KEY_EXPIRY).toString();
    if (s.isEmpty()) return QDateTime();
    return QDateTime::fromString(s, Qt::ISODate);
}

void TokenStorage::clearToken()
{
    QSettings settings("BusinessAnalysisAgent", "auth");
    settings.remove(KEY_TOKEN);
    settings.remove(KEY_REFRESH);
    settings.remove(KEY_EXPIRY);
}

bool TokenStorage::isTokenValid() const
{
    QString token = loadToken();
    if (token.isEmpty()) return false;

    QDateTime expiry = loadExpiry();
    if (!expiry.isValid()) return true;  // 无过期时间视为有效

    // 提前5分钟视为过期
    return QDateTime::currentDateTime().addSecs(300) < expiry;
}
