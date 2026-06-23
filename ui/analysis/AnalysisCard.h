#pragma once
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "../../core/models/AnalysisResult.h"

// ============================================================
// AnalysisCard - 单条分析结果卡片（同比/环比场景）
// 展示：当期值、对比期值、变化率（红/绿箭头）
// ============================================================
class AnalysisCard : public QWidget
{
    Q_OBJECT
public:
    explicit AnalysisCard(const AnalysisItem& item,
                          const QString& unit,
                          QWidget* parent = nullptr);

private:
    void setupUi(const AnalysisItem& item, const QString& unit);
};
