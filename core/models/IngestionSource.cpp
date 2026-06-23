#include "IngestionSource.h"

IngestionSource IngestionSource::fromJson(const QJsonObject& obj)
{
    IngestionSource s;
    s.id           = obj.value("id").toInt();
    s.name         = obj.value("name").toString();
    s.dbType       = Constants::stringToDbType(obj.value("db_type").toString());
    s.host         = obj.value("host").toString();
    s.port         = obj.value("port").toInt(3306);
    s.dbName       = obj.value("db_name").toString();
    s.username     = obj.value("username").toString();
    s.apiUrl       = obj.value("api_url").toString();
    s.status       = obj.value("status").toString();
    s.lastSyncTime = obj.value("last_sync_time").toString();
    s.recordCount  = obj.value("record_count").toInt();
    return s;
}

QJsonObject IngestionSource::toJson() const
{
    QJsonObject obj;
    obj["id"]            = id;
    obj["name"]          = name;
    obj["db_type"]       = Constants::dbTypeToString(dbType);
    obj["host"]          = host;
    obj["port"]          = port;
    obj["db_name"]       = dbName;
    obj["username"]      = username;
    obj["api_url"]       = apiUrl;
    obj["status"]        = status;
    obj["last_sync_time"]= lastSyncTime;
    obj["record_count"]  = recordCount;
    return obj;
}
