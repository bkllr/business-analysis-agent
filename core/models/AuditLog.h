#pragma once
#include <QString>
#include <QJsonObject>

struct AuditLog
{
    int     id        = 0;
    int     userId    = 0;
    QString username;
    QString action;      // 操作类型（query/create/update/delete）
    QString target;      // 操作对象（指标名/数据源名等）
    QString timestamp;
    QString detail;      // 详细信息
    QString ipAddr;      // IP地址

    static AuditLog fromJson(const QJsonObject& obj);
};
