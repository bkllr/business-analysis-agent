#include "UserModel.h"
#include <QJsonArray>

UserModel UserModel::fromJson(const QJsonObject& obj)
{
    UserModel user;
    user.id          = obj.value("id").toInt();
    user.username    = obj.value("username").toString();
    user.displayName = obj.value("display_name").toString(user.username);
    user.role        = Constants::stringToRole(obj.value("role").toString());
    user.departmentCode = obj.value("department_code").toString();

    // 省份编码列表
    QJsonArray provinces = obj.value("province_codes").toArray();
    for (const QJsonValue& v : provinces) {
        if (v.isString()) user.provinceCodes << v.toString();
    }

    // 地市编码列表
    QJsonArray cities = obj.value("city_codes").toArray();
    for (const QJsonValue& v : cities) {
        if (v.isString()) user.cityCodes << v.toString();
    }

    return user;
}

QJsonObject UserModel::toJson() const
{
    QJsonObject obj;
    obj["id"]              = id;
    obj["username"]        = username;
    obj["display_name"]    = displayName;
    obj["role"]            = QString(Constants::roleToString(role));
    obj["department_code"] = departmentCode;
    obj["province_codes"]  = QJsonArray::fromStringList(provinceCodes);
    obj["city_codes"]      = QJsonArray::fromStringList(cityCodes);
    return obj;
}
