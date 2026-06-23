#include "ReportTask.h"

ReportTask ReportTask::fromJson(const QJsonObject& obj)
{
    ReportTask task;
    task.id             = obj.value("id").toInt();
    task.title          = obj.value("title").toString();
    task.month          = obj.value("month").toString();
    task.status         = obj.value("status").toString();
    task.statusDisplay  = obj.value("status_display").toString();
    task.filePath       = obj.value("file_path").toString();
    task.createTime     = obj.value("create_time").toString();
    task.finishTime     = obj.value("finish_time").toString();
    task.errorMsg       = obj.value("error_msg").toString();

    QString typeStr = obj.value("type").toString().toLower();
    task.reportType = (typeStr == "pdf") ? Constants::ReportType::PDF
                                         : Constants::ReportType::Word;
    return task;
}
