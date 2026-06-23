#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include "../../core/models/AnalysisResult.h"

QT_BEGIN_NAMESPACE
class QChartView;
class QChart;
QT_END_NAMESPACE

// ============================================================
// TrendChart - 趋势折线图组件（分析页专用）
// ============================================================
class TrendChart : public QWidget
{
    Q_OBJECT
public:
    explicit TrendChart(QWidget* parent = nullptr);
    void setData(const AnalysisResult& result);
    void clear();

    QSize sizeHint() const override { return QSize(700, 300); }

private:
    QVBoxLayout*            m_layout    = nullptr;
    QChartView*   m_chartView = nullptr;
};
