#pragma once
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QJsonArray>

// ============================================================
// ApiResponse - 统一 API 响应解析模型
// 对应服务端格式: {"code":200,"message":"success","data":{...},"suggestions":[...]}
// ============================================================
class ApiResponse
{
public:
    ApiResponse() = default;

    int          code;          // HTTP 业务状态码
    QString      message;       // 描述信息
    QJsonObject  data;          // 业务数据
    QStringList  suggestions;   // 推荐指标列表（解析失败时使用）

    // 是否成功
    bool isSuccess() const { return code == 200; }

    // 错误描述（code != 200 时）
    QString errorDescription() const;

    // 从原始 JSON 字节流解析
    static ApiResponse fromJson(const QByteArray& rawJson);

    // 构造一个本地错误响应（网络超时/连接失败等）
    static ApiResponse networkError(const QString& msg);
};
