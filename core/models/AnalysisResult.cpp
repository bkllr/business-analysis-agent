#include "AnalysisResult.h"

static Constants::AnomalyFlag parseAnomalyFlag(const QString& s)
{
    if (s == "RedArrow")   return Constants::AnomalyFlag::RedArrow;
    if (s == "GreenArrow") return Constants::AnomalyFlag::GreenArrow;
    return Constants::AnomalyFlag::None;
}

AnalysisItem AnalysisItem::fromJson(const QJsonObject& obj)
{
    AnalysisItem item;
    item.label       = obj.value("label").toString();
    item.current     = obj.value("current").toDouble();
    item.previous    = obj.value("previous").toDouble();
    item.changeRate  = obj.value("change_rate").toDouble();
    if (obj.value("anomaly_flag").isBool()) {
        item.anomalyFlag = obj.value("anomaly_flag").toBool()
                           ? Constants::AnomalyFlag::RedArrow
                           : Constants::AnomalyFlag::None;
    } else {
        item.anomalyFlag = parseAnomalyFlag(obj.value("anomaly_flag").toString());
    }
    item.rank        = obj.value("rank").toInt();
    return item;
}

AnalysisResult AnalysisResult::fromJson(const QJsonObject& obj)
{
    AnalysisResult r;
    QString typeStr = obj.value("type").toString();
    if (typeStr == "YoY")     r.type = Constants::AnalysisType::YoY;
    else if (typeStr == "MoM") r.type = Constants::AnalysisType::MoM;
    else if (typeStr == "Trend")   r.type = Constants::AnalysisType::Trend;
    else if (typeStr == "Ranking") r.type = Constants::AnalysisType::Ranking;
    else if (typeStr == "Anomaly") r.type = Constants::AnalysisType::Anomaly;
    else if (typeStr == "forecast") r.type = Constants::AnalysisType::Trend;

    r.title          = obj.value("title").toString();
    r.indicatorCode  = obj.value("indicator_code").toString();
    r.indicatorName  = obj.value("indicator_name").toString();
    r.unit           = obj.value("unit").toString();

    QJsonArray arr = obj.value("items").toArray();
    for (const QJsonValue& v : arr) {
        if (v.isObject()) {
            r.items.append(AnalysisItem::fromJson(v.toObject()));
        }
    }
    return r;
}
