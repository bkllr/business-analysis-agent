#include "IndicatorDef.h"

IndicatorDef IndicatorDef::fromJson(const QJsonObject& obj)
{
    IndicatorDef d;
    d.id              = obj.value("id").toInt();
    d.code            = obj.value("code").toString();
    d.name            = obj.value("name").toString();
    d.unit            = obj.value("unit").toString();
    d.categoryCode    = obj.value("category_code").toString();
    d.categoryName    = obj.value("category_name").toString();
    d.sourceDesc      = obj.value("source_desc").toString();
    d.calcExpression  = obj.value("calc_expression").toString();
    d.dataSource      = obj.value("data_source").toString();
    d.department      = obj.value("department").toString();
    d.lastUpdateTime  = obj.value("last_update_time").toString();
    d.status          = obj.value("status").toString("active");
    return d;
}

QJsonObject IndicatorDef::toJson() const
{
    QJsonObject obj;
    obj["id"]              = id;
    obj["code"]            = code;
    obj["name"]            = name;
    obj["unit"]            = unit;
    obj["category_code"]   = categoryCode;
    obj["category_name"]   = categoryName;
    obj["source_desc"]     = sourceDesc;
    obj["calc_expression"] = calcExpression;
    obj["data_source"]     = dataSource;
    obj["department"]      = department;
    obj["last_update_time"]= lastUpdateTime;
    obj["status"]          = status;
    return obj;
}
