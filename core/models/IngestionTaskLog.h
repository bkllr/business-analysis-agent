#pragma once
#include <QString>
#include <QJsonObject>

struct IngestionTaskLog
{
    int     id          = 0;
    int     sourceId    = 0;
    QString sourceName;
    QString startTime;
    QString endTime;
    QString status;       // running / success / failed
    int     recordCount = 0;
    QString errorMsg;

    static IngestionTaskLog fromJson(const QJsonObject& obj);
};
