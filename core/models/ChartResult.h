#pragma once
#include "../config/Constants.h"
#include <QString>
#include <QStringList>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>

// ============================================================
// ChartSeries - 图表单条系列数据
// ============================================================
struct ChartSeries
{
    QString         name;
    QList<double>   values;

    static ChartSeries fromJson(const QJsonObject& obj);
};

// ============================================================
// ChartAnnotation - 图表标注（红绿箭头等）
// ============================================================
struct ChartAnnotation
{
    int     index  = 0;   // 对应 labels 的下标
    QString flag;         // "RedArrow" | "GreenArrow"
    QString text;         // 标注文字（如 "-10.7%"）
};

// ============================================================
// ChartResult - 通用图表数据结果
// ============================================================
struct ChartResult
{
    Constants::ChartType    chartType = Constants::ChartType::Bar;
    QString                 title;
    QStringList             labels;         // X轴标签 / 饼图分块标签
    QList<ChartSeries>      seriesList;     // 多系列数据
    QString                 unit;           // 数值单位
    QList<ChartAnnotation>  annotations;    // 红绿箭头标注

    bool isEmpty() const { return seriesList.isEmpty(); }

    static ChartResult fromJson(const QJsonObject& obj);
};
