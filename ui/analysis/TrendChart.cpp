#include "TrendChart.h"
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QPainter>
#include <QPen>
#include <QColor>

TrendChart::TrendChart(QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
}

void TrendChart::clear()
{
    if (m_chartView) {
        m_layout->removeWidget(m_chartView);
        delete m_chartView;
        m_chartView = nullptr;
    }
}

void TrendChart::setData(const AnalysisResult& result)
{
    clear();

    auto* chart = new QChart();
    chart->setTitle(result.title.isEmpty()
                    ? (result.indicatorName + " 趋势")
                    : result.title);
    const bool hasForecast = result.title.contains("预测") || result.title.contains("预警");
    chart->legend()->setVisible(hasForecast);

    auto* series = new QLineSeries();
    series->setName(hasForecast ? "实际值" : result.indicatorName);

    auto* forecastSeries = hasForecast ? new QLineSeries() : nullptr;
    if (forecastSeries) {
        forecastSeries->setName("预测值");
        QPen pen(QColor("#F59E0B"));
        pen.setWidth(2);
        pen.setStyle(Qt::DashLine);
        forecastSeries->setPen(pen);
    }

    QStringList labels;
    for (int i = 0; i < result.items.size(); ++i) {
        const auto& item = result.items.at(i);
        labels << item.label;
        if (hasForecast && item.previous != 0.0 && forecastSeries) {
            if (forecastSeries->count() == 0 && i > 0) {
                const auto& prevItem = result.items.at(i - 1);
                forecastSeries->append(i - 1, prevItem.current);
            }
            forecastSeries->append(i, item.current);
        } else {
            series->append(i, item.current);
        }
    }

    // 高亮异常点
    for (int i = 0; i < result.items.size(); ++i) {
        const auto& item = result.items.at(i);
        if (item.anomalyFlag != Constants::AnomalyFlag::None) {
            // 使用不同颜色的点标注（一期简化：文字提示）
            Q_UNUSED(item)
        }
    }

    chart->addSeries(series);
    if (forecastSeries && forecastSeries->count() > 0) {
        chart->addSeries(forecastSeries);
    }

    auto* axisX = new QBarCategoryAxis();
    axisX->append(labels);

    // 根据标签数量和长度动态调整字体，避免截断
    int maxLabelLen = 0;
    for (const QString& label : labels) {
        maxLabelLen = qMax(maxLabelLen, label.length());
    }
    if (labels.size() > 6 || maxLabelLen > 4) {
        axisX->setLabelsAngle(-45);
        QFont f = axisX->labelsFont();
        f.setPointSize(8);
        axisX->setLabelsFont(f);
        chart->setMargins(QMargins(8, 8, 8, 55));
    }
    if (labels.size() > 12 || maxLabelLen > 6) {
        axisX->setLabelsAngle(-60);
        QFont f = axisX->labelsFont();
        f.setPointSize(7);
        axisX->setLabelsFont(f);
        chart->setMargins(QMargins(8, 8, 8, 65));
    }

    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);
    if (forecastSeries && forecastSeries->count() > 0) {
        forecastSeries->attachAxis(axisX);
    }

    auto* axisY = new QValueAxis();
    if (!result.unit.isEmpty()) axisY->setTitleText(result.unit);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);
    if (forecastSeries && forecastSeries->count() > 0) {
        forecastSeries->attachAxis(axisY);
    }

    chart->setAnimationOptions(QChart::SeriesAnimations);

    m_chartView = new QChartView(chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(320);
    m_layout->addWidget(m_chartView);
}
