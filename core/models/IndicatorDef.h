#pragma once
#include "../config/Constants.h"
#include <QString>
#include <QJsonObject>

// ============================================================
// IndicatorDef - 指标定义模型
// ============================================================
struct IndicatorDef
{
    int     id              = 0;
    QString code;           // 指标编码（唯一标识）
    QString name;           // 指标名称
    QString unit;           // 单位（元/个/%等）
    QString categoryCode;   // 所属分类编码
    QString categoryName;   // 所属分类名称
    QString sourceDesc;     // 来源说明（数据源表名等）
    QString calcExpression; // 计算公式描述
    QString dataSource;     // 数据来源表名
    QString department;     // 责任部门
    QString lastUpdateTime; // 最近更新时间
    QString status;         // 状态（active/inactive）

    static IndicatorDef fromJson(const QJsonObject& obj);
    QJsonObject toJson() const;
};
