#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include <QMap>
#include <QPen>
#include <QColor>
#include "../../core/models/ChartResult.h"

QT_BEGIN_NAMESPACE
class QChartView;
class QChart;
class QLineSeries;
class QBarSet;
class QPieSlice;
class QScrollArea;
QT_END_NAMESPACE

// ============================================================
// ChartWidget - 图表渲染组件
// 支持 Line / Bar / Pie / HorizontalBar 四种类型
// Gauge 一期用自绘 paintEvent 实现
// ============================================================
class ChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ChartWidget(QWidget* parent = nullptr);
    explicit ChartWidget(const ChartResult& result, QWidget* parent = nullptr);

    void setChartData(const ChartResult& result);
    void clear();

    QSize sizeHint() const override { return QSize(560, 320); }

private slots:
    void onLineSeriesHovered(const QPointF& point, bool state,
                             QLineSeries* series,
                             const QStringList& labels, const QString& unit);
    void onBarSetHovered(bool status, int index,
                         QBarSet* barSet,
                         const QStringList& labels, const QString& unit);
    void onPieSliceHovered(bool state, QPieSlice* slice);
    void exportChartToPng();

private:
    void buildLineChart(const ChartResult& result);
    void buildBarChart(const ChartResult& result);
    void buildPieChart(const ChartResult& result);
    void buildHorizontalBarChart(const ChartResult& result);
    void buildGaugeChart(const ChartResult& result);
    void applyAnnotations(const ChartResult& result);

    void setupChartView(QChartView* view, bool useScrollArea = false);
    void showExportMenu(const QPoint& globalPos);

    void highlightLineSeries(QLineSeries* target, bool highlight);
    void resetLineSeriesStyle();

    void highlightBarSet(QBarSet* target, bool highlight);
    void resetBarSetStyle();

    QVBoxLayout* m_layout     = nullptr;
    QScrollArea* m_scrollArea = nullptr;
    QChartView*  m_chartView  = nullptr;
    QChart*      m_chart      = nullptr;

    // 高亮前原始样式
    QMap<QLineSeries*, QPen>   m_originalLinePens;
    QMap<QBarSet*, QColor>     m_originalBarColors;
    QMap<QBarSet*, QColor>     m_originalBarBorderColors;

    // 规格参数
    double m_gaugeValue = 0.0;
    QString m_gaugeTitle;
    QString m_gaugeUnit;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
};
