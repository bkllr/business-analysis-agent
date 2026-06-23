#pragma once
#include "../config/Constants.h"
#include <QString>
#include <QJsonObject>

struct ReportTask
{
    int                   id         = 0;
    QString               title;
    QString               month;          // 格式：2026-05
    Constants::ReportType reportType = Constants::ReportType::Word;
    QString               status;         // pending / running / success / failed
    QString               statusDisplay;  // 待处理 / 生成中 / 已完成 / 失败
    QString               filePath;       // 服务端文件路径（用于下载）
    QString               createTime;
    QString               finishTime;
    QString               errorMsg;

    static ReportTask fromJson(const QJsonObject& obj);
};
