#pragma once
#include <QString>
#include <QDateTime>

// ============================================================
// TokenStorage - JWT Token 本地持久化存储
// ============================================================
class TokenStorage
{
public:
    static TokenStorage* instance();

    // 保存 Token
    void saveToken(const QString& token, const QDateTime& expiresAt = QDateTime());
    void saveRefreshToken(const QString& refreshToken);

    // 读取 Token
    QString   loadToken() const;
    QString   loadRefreshToken() const;
    QDateTime loadExpiry() const;

    // 清除 Token（登出时调用）
    void clearToken();

    // Token 是否有效（存在且未过期）
    bool isTokenValid() const;

private:
    TokenStorage() = default;
    static TokenStorage* s_instance;

    static const QString KEY_TOKEN;
    static const QString KEY_REFRESH;
    static const QString KEY_EXPIRY;
};
