#include "AuditLog.h"

AuditLog AuditLog::fromJson(const QJsonObject& obj)
{
    AuditLog log;
    log.id        = obj.value("id").toInt();
    log.userId    = obj.value("user_id").toInt();
    log.username  = obj.value("username").toString();
    log.action    = obj.value("action").toString();
    log.target    = obj.value("target").toString();
    log.timestamp = obj.value("timestamp").toString();
    log.detail    = obj.value("detail").toString();
    log.ipAddr    = obj.value("ip_addr").toString();
    return log;
}
