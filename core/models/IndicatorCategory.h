#pragma once
#include <QString>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>

// ============================================================
// IndicatorCategory - 指标分类（树状结构，6大主题）
// ============================================================
struct IndicatorCategory
{
    QString code;
    QString name;
    QString parentCode;   // 空表示顶级
    int     level     = 1;
    int     sortOrder = 0;

    QList<IndicatorCategory> children; // 构建树时填充

    bool isRoot() const { return parentCode.isEmpty(); }

    static IndicatorCategory fromJson(const QJsonObject& obj);
    QJsonObject toJson() const;

    // 从扁平列表构建树（按 parentCode）
    static QList<IndicatorCategory> buildTree(const QList<IndicatorCategory>& flat);
};
