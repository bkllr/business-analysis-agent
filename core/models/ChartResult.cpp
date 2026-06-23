#include "ChartResult.h"

ChartSeries ChartSeries::fromJson(const QJsonObject& obj)
{
    ChartSeries s;
    s.name = obj.value("name").toString();
    // 服务端字段名为 "data"，兼容 Mock 的 "values"
    QJsonArray valArr = obj.value("data").toArray();
    if (valArr.isEmpty()) valArr = obj.value("values").toArray();
    for (const QJsonValue& v : valArr) {
        s.values.append(v.toDouble());
    }
    return s;
}

ChartResult ChartResult::fromJson(const QJsonObject& obj)
{
    ChartResult r;
    r.chartType = Constants::stringToChartType(obj.value("type").toString());
    r.title     = obj.value("title").toString();
    r.unit      = obj.value("unit").toString();

    // labels
    QJsonArray labelsArr = obj.value("labels").toArray();
    for (const QJsonValue& v : labelsArr) {
        r.labels << v.toString();
    }

    // series
    QJsonArray seriesArr = obj.value("series").toArray();
    for (const QJsonValue& v : seriesArr) {
        if (v.isObject()) {
            r.seriesList.append(ChartSeries::fromJson(v.toObject()));
        }
    }

    // annotations
    QJsonArray annotArr = obj.value("annotations").toArray();
    for (const QJsonValue& v : annotArr) {
        if (v.isObject()) {
            QJsonObject ao = v.toObject();
            ChartAnnotation annot;
            annot.index = ao.value("index").toInt();
            annot.flag  = ao.value("flag").toString();
            annot.text  = ao.value("text").toString();
            r.annotations.append(annot);
        }
    }

    return r;
}
