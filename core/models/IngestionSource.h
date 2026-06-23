#pragma once
#include "../config/Constants.h"
#include <QString>
#include <QJsonObject>

struct IngestionSource
{
    int              id       = 0;
    QString          name;
    Constants::DbType dbType  = Constants::DbType::MySQL;
    QString          host;
    int              port     = 3306;
    QString          dbName;
    QString          username;
    QString          apiUrl;           // REST 类型使用
    QString          status;           // active / error / inactive
    QString          lastSyncTime;
    int              recordCount = 0;

    static IngestionSource fromJson(const QJsonObject& obj);
    QJsonObject toJson() const;
};
