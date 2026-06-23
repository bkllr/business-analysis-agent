#include "IngestionTaskLog.h"

IngestionTaskLog IngestionTaskLog::fromJson(const QJsonObject& obj)
{
    IngestionTaskLog log;
    log.id          = obj.value("id").toInt();
    log.sourceId    = obj.value("source_id").toInt();
    log.sourceName  = obj.value("source_name").toString();
    log.startTime   = obj.value("start_time").toString();
    log.endTime     = obj.value("end_time").toString();
    log.status      = obj.value("status").toString();
    log.recordCount = obj.value("record_count").toInt();
    log.errorMsg    = obj.value("error_msg").toString();
    return log;
}
