#pragma once
#include <QObject>
#include <QString>
#include <QUrl>
#include <QNetworkRequest>
#include <QJsonObject>
#include <QMap>

// ============================================================
// RequestBuilder - 链式构建 HTTP 请求
// ============================================================
class RequestBuilder
{
public:
    explicit RequestBuilder(const QString& baseUrl);

    // 设置路径（相对于baseUrl，如 "/api/auth/login"）
    RequestBuilder& setPath(const QString& path);

    // 添加 URL 查询参数
    RequestBuilder& addQueryParam(const QString& key, const QString& value);

    // 设置请求头
    RequestBuilder& setHeader(const QString& key, const QString& value);

    // 设置 JWT Authorization 头
    RequestBuilder& setAuthHeader(const QString& token);

    // 设置 JSON 请求体
    RequestBuilder& setJsonBody(const QJsonObject& body);

    // 构建 QNetworkRequest
    QNetworkRequest build() const;

    // 获取请求体字节
    QByteArray bodyBytes() const;

private:
    QString                 m_baseUrl;
    QString                 m_path;
    QMap<QString, QString>  m_queryParams;
    QMap<QString, QString>  m_headers;
    QJsonObject             m_body;
};
