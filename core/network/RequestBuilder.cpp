#include "RequestBuilder.h"
#include <QUrlQuery>
#include <QJsonDocument>

RequestBuilder::RequestBuilder(const QString& baseUrl)
    : m_baseUrl(baseUrl)
{
    // 默认 JSON Content-Type
    m_headers["Content-Type"] = "application/json";
}

RequestBuilder& RequestBuilder::setPath(const QString& path)
{
    m_path = path;
    return *this;
}

RequestBuilder& RequestBuilder::addQueryParam(const QString& key, const QString& value)
{
    m_queryParams[key] = value;
    return *this;
}

RequestBuilder& RequestBuilder::setHeader(const QString& key, const QString& value)
{
    m_headers[key] = value;
    return *this;
}

RequestBuilder& RequestBuilder::setAuthHeader(const QString& token)
{
    m_headers["Authorization"] = "Bearer " + token;
    return *this;
}

RequestBuilder& RequestBuilder::setJsonBody(const QJsonObject& body)
{
    m_body = body;
    return *this;
}

QNetworkRequest RequestBuilder::build() const
{
    QUrl url(m_baseUrl + m_path);

    // 附加查询参数
    if (!m_queryParams.isEmpty()) {
        QUrlQuery query;
        for (auto it = m_queryParams.constBegin(); it != m_queryParams.constEnd(); ++it) {
            query.addQueryItem(it.key(), it.value());
        }
        url.setQuery(query);
    }

    QNetworkRequest request(url);

    // 设置所有请求头
    for (auto it = m_headers.constBegin(); it != m_headers.constEnd(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }

    return request;
}

QByteArray RequestBuilder::bodyBytes() const
{
    if (m_body.isEmpty()) return QByteArray();
    return QJsonDocument(m_body).toJson(QJsonDocument::Compact);
}
