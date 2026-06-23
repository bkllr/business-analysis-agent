#pragma once
#include "../config/Constants.h"
#include <QString>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>

// ============================================================
// AnalysisItem - 单条分析结果（同比/环比/排名/异常）
// ============================================================
struct AnalysisItem
{
    QString              label;        // 标签（省份名/月份/指标名）
    double               current    = 0.0;  // 当期值
    double               previous   = 0.0;  // 对比期值（同比/环比）
    double               changeRate = 0.0;  // 变化率（%）
    Constants::AnomalyFlag anomalyFlag = Constants::AnomalyFlag::None;
    int                  rank       = 0;    // 排名（仅排名分析有效）

    static AnalysisItem fromJson(const QJsonObject& obj);
};

// ============================================================
// AnalysisResult - 分析结果主体
// ============================================================
struct AnalysisResult
{
    Constants::AnalysisType type = Constants::AnalysisType::YoY;
    QString                 title;
    QString                 indicatorCode;
    QString                 indicatorName;
    QString                 unit;
    QList<AnalysisItem>     items;

    bool isEmpty() const { return items.isEmpty(); }

    static AnalysisResult fromJson(const QJsonObject& obj);
};
