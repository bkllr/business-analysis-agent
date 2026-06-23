#pragma once
#include "../config/Constants.h"
#include <QString>
#include <QStringList>
#include <QJsonObject>

// ============================================================
// UserModel - 当前登录用户数据模型
// ============================================================
class UserModel
{
public:
    UserModel() = default;

    int                id;
    QString            username;
    QString            displayName;
    Constants::Role    role    = Constants::Role::Unknown;
    QStringList        provinceCodes;   // 可访问的省份编码列表
    QStringList        cityCodes;       // 可访问的地市编码列表
    QString            departmentCode;  // 部门编码（一期仅打标）
    QString            createdAt;        // 账号创建时间（管理页面展示用）

    // 是否为全国级别（集团/管理员/运维）
    bool canViewNational() const {
        return role == Constants::Role::GroupAdmin    ||
               role == Constants::Role::PlatformAdmin ||
               role == Constants::Role::IndicatorAdmin ||
               role == Constants::Role::OpsAdmin;
    }

    // 是否可以访问指定省份
    bool canViewProvince(const QString& provinceCode) const {
        if (canViewNational()) return true;
        return provinceCodes.contains(provinceCode);
    }

    // 是否可以访问指定地市
    bool canViewCity(const QString& cityCode) const {
        if (canViewNational()) return true;
        if (role == Constants::Role::ProvinceBiz) return cityCodes.contains(cityCode);
        if (role == Constants::Role::CityBiz)     return cityCodes.contains(cityCode);
        return false;
    }

    // 是否可以管理指标（指标管理员或平台管理员）
    bool canManageIndicators() const {
        return role == Constants::Role::IndicatorAdmin ||
               role == Constants::Role::PlatformAdmin;
    }

    // 是否可以管理系统（平台管理员或运维管理员）
    bool canManageSystem() const {
        return role == Constants::Role::PlatformAdmin ||
               role == Constants::Role::OpsAdmin;
    }

    // 是否可以管理数据接入
    bool canManageIngestion() const {
        return role == Constants::Role::PlatformAdmin ||
               role == Constants::Role::OpsAdmin;
    }

    // 角色中文显示名
    QString roleDisplayName() const {
        return Constants::roleToString(role);
    }

    bool isValid() const { return id > 0 && role != Constants::Role::Unknown; }

    // 从 JSON 解析（服务端返回的 user 对象）
    static UserModel fromJson(const QJsonObject& obj);

    // 序列化为 JSON（用于本地存储）
    QJsonObject toJson() const;
};
