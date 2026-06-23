#include "IndicatorCategory.h"
#include <QMap>

IndicatorCategory IndicatorCategory::fromJson(const QJsonObject& obj)
{
    IndicatorCategory cat;
    cat.code       = obj.value("code").toString();
    cat.name       = obj.value("name").toString();
    cat.parentCode = obj.value("parent_code").toString();
    cat.level      = obj.value("level").toInt(1);
    cat.sortOrder  = obj.value("sort_order").toInt(0);
    return cat;
}

QJsonObject IndicatorCategory::toJson() const
{
    QJsonObject obj;
    obj["code"]        = code;
    obj["name"]        = name;
    obj["parent_code"] = parentCode;
    obj["level"]       = level;
    obj["sort_order"]  = sortOrder;
    return obj;
}

QList<IndicatorCategory> IndicatorCategory::buildTree(const QList<IndicatorCategory>& flat)
{
    QMap<QString, IndicatorCategory> map;
    for (const auto& cat : flat) {
        map[cat.code] = cat;
    }

    QList<IndicatorCategory> roots;
    for (const auto& cat : flat) {
        if (cat.parentCode.isEmpty()) {
            roots.append(cat);
        } else if (map.contains(cat.parentCode)) {
            map[cat.parentCode].children.append(cat);
        }
    }
    return roots;
}
