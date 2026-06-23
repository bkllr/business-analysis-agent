#include "ApiResponse.h"
#include <QJsonDocument>
#include <QJsonArray>

ApiResponse ApiResponse::fromJson(const QByteArray& rawJson)
{
    ApiResponse resp;
    resp.code = 500;
    resp.message = "解析响应失败";

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(rawJson, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        resp.message = QString("JSON解析错误: %1").arg(parseError.errorString());
        return resp;
    }

    QJsonObject root = doc.object();
    resp.code    = root.value("code").toInt(500);
    resp.message = root.value("message").toString();

    // data 字段
    if (root.contains("data") && root["data"].isObject()) {
        resp.data = root["data"].toObject();
    }

    // suggestions 字段
    if (root.contains("suggestions") && root["suggestions"].isArray()) {
        QJsonArray arr = root["suggestions"].toArray();
        for (const QJsonValue& v : arr) {
            if (v.isString()) {
                resp.suggestions << v.toString();
            }
        }
    }

    return resp;
}

ApiResponse ApiResponse::networkError(const QString& msg)
{
    ApiResponse resp;
    resp.code    = -1;
    resp.message = msg;
    return resp;
}

QString ApiResponse::errorDescription() const
{
    if (code == 200) return QString();
    if (code == -1)  return QString("网络错误: %1").arg(message);
    if (code == 401) return "未登录或登录已过期，请重新登录";
    if (code == 403) return "无权限访问该数据";
    if (code == 404) return "请求的资源不存在";
    if (code == 400) return QString("请求错误: %1").arg(message);
    if (code == 500) return QString("服务器内部错误: %1").arg(message);
    return message;
}
