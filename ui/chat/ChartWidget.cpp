#include "ChartWidget.h"
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QHorizontalBarSeries>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QPainter>
#include <QPainterPath>
#include <QFont>
#include <QFontMetrics>
#include <QToolTip>
#include <QCursor>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QApplication>
#include <QContextMenuEvent>
#include <QMessageBox>
#include <QScrollArea>
#include <QLabel>

ChartWidget::ChartWidget(QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    setMinimumWidth(400);
    setMaximumWidth(720);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

ChartWidget::ChartWidget(const ChartResult& result, QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    // 设置 QToolTip 样式：白底黑字，高对比度
    QPalette tipPal;
    tipPal.setColor(QPalette::ToolTipBase, QColor("#FFFFFF"));
    tipPal.setColor(QPalette::ToolTipText, QColor("#333333"));
    QApplication::setPalette(tipPal, "QTipLabel");

    // 根据图表类型和标签数量动态设置宽度
    int labelCount = result.labels.size();
    int maxLabelLen = 0;
    for (const QString& label : result.labels) {
        maxLabelLen = qMax(maxLabelLen, label.length());
    }

    // HorizontalBar/Pie 需要更多空间展示标签
    bool needsWide = (result.chartType == Constants::ChartType::HorizontalBar ||
                      result.chartType == Constants::ChartType::Pie);

    int minW, maxW;
    if (needsWide) {
        minW = qMax(800, maxLabelLen * 24 + 300);
        maxW = minW + 400;
    } else {
        minW = qMax(400, labelCount * 28 + 120);
        maxW = qMax(minW, qMin(minW + 300, 1200));
    }
    setMinimumWidth(minW);
    setMaximumWidth(maxW);

    setChartData(result);
}

void ChartWidget::clear()
{
    if (m_chartView) {
        m_chartView->removeEventFilter(this);
        if (m_chartView->viewport())
            m_chartView->viewport()->removeEventFilter(this);
        delete m_chartView;
        m_chartView = nullptr;
        m_chart = nullptr;
    }
    if (m_scrollArea) {
        m_layout->removeWidget(m_scrollArea);
        delete m_scrollArea;
        m_scrollArea = nullptr;
    }
    m_originalLinePens.clear();
    m_originalBarColors.clear();
    m_gaugeValue = 0.0;
    m_gaugeTitle.clear();
    m_gaugeUnit.clear();
}

void ChartWidget::setChartData(const ChartResult& result)
{
    clear();

    using ChartType = Constants::ChartType;
    switch (result.chartType) {
    case ChartType::Line:         buildLineChart(result);          break;
    case ChartType::Bar:          buildBarChart(result);           break;
    case ChartType::Pie:          buildPieChart(result);           break;
    case ChartType::HorizontalBar:buildHorizontalBarChart(result); break;
    case ChartType::Gauge:        buildGaugeChart(result);         break;
    default:                      buildBarChart(result);           break;
    }
}

// ----------------------------------------------------------------
// 图表视图公共配置
// ----------------------------------------------------------------
void ChartWidget::setupChartView(QChartView* view, bool useScrollArea)
{
    view->setRenderHint(QPainter::Antialiasing);
    view->setMinimumHeight(280);
    view->setMinimumWidth(400);
    view->installEventFilter(this);
    if (view->viewport())
        view->viewport()->installEventFilter(this);
    view->setContextMenuPolicy(Qt::DefaultContextMenu);

    if (useScrollArea) {
        m_scrollArea = new QScrollArea(this);
        m_scrollArea->setWidgetResizable(true);
        m_scrollArea->setWidget(view);
        m_scrollArea->setMinimumHeight(320);
        m_scrollArea->setMaximumHeight(600);
        m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_layout->addWidget(m_scrollArea);
    } else {
        m_layout->addWidget(view);
    }
}

bool ChartWidget::eventFilter(QObject* watched, QEvent* event)
{
    QWidget* watchedWidget = qobject_cast<QWidget*>(watched);
    bool isChartViewOrViewport = watchedWidget && m_chartView &&
                                 (watchedWidget == m_chartView ||
                                  watchedWidget == m_chartView->viewport());
    if (isChartViewOrViewport && event->type() == QEvent::ContextMenu) {
        auto* ctx = static_cast<QContextMenuEvent*>(event);
        showExportMenu(ctx->globalPos());
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void ChartWidget::contextMenuEvent(QContextMenuEvent* event)
{
    showExportMenu(event->globalPos());
}

void ChartWidget::showExportMenu(const QPoint& globalPos)
{
    if (!m_chartView) return;

    QMenu menu(this);
    QAction* exportAction = menu.addAction(tr("导出图表"));
    connect(exportAction, &QAction::triggered, this, &ChartWidget::exportChartToPng);
    menu.exec(globalPos);
}

void ChartWidget::exportChartToPng()
{
    if (!m_chartView) return;

    QString fileName = QFileDialog::getSaveFileName(
        this, tr("导出图表"), QString(), tr("PNG 图片 (*.png)"));
    if (fileName.isEmpty()) return;

    if (!fileName.endsWith(".png", Qt::CaseInsensitive))
        fileName.append(".png");

    QPixmap pixmap = m_chartView->grab();
    if (pixmap.save(fileName, "PNG")) {
        QMessageBox::information(this, tr("导出成功"),
                                 tr("图表已保存到：%1").arg(fileName));
    } else {
        QMessageBox::warning(this, tr("导出失败"),
                             tr("无法保存文件：%1").arg(fileName));
    }
}

// ----------------------------------------------------------------
// 折线图
// ----------------------------------------------------------------
void ChartWidget::buildLineChart(const ChartResult& result)
{
    auto* chart = new QChart();
    chart->setTitle(result.title);
    chart->legend()->setVisible(result.seriesList.size() > 1);
    chart->setBackgroundBrush(Qt::white);
    chart->setPlotAreaBackgroundBrush(QColor("#fafafa"));
    chart->setPlotAreaBackgroundVisible(true);

    for (const auto& s : result.seriesList) {
        auto* series = new QLineSeries();
        series->setName(s.name);
        series->setPointsVisible(true);
        for (int i = 0; i < s.values.size(); ++i) {
            series->append(i, s.values.at(i));
        }
        m_originalLinePens.insert(series, series->pen());
        chart->addSeries(series);

        connect(series, &QLineSeries::hovered,
                this, [this, series, labels = result.labels, unit = result.unit]
                       (const QPointF& point, bool state) {
                    onLineSeriesHovered(point, state, series, labels, unit);
                });
    }

    // X轴
    auto* axisX = new QBarCategoryAxis();
    axisX->append(result.labels);

    // 根据标签数量和长度动态调整字体，避免截断
    int maxLabelLen = 0;
    for (const QString& label : result.labels) {
        maxLabelLen = qMax(maxLabelLen, label.length());
    }
    if (result.labels.size() > 6 || maxLabelLen > 4) {
        axisX->setLabelsAngle(-45);
        QFont labelFont = axisX->labelsFont();
        labelFont.setPointSize(8);
        axisX->setLabelsFont(labelFont);
        chart->setMargins(QMargins(50, 8, 8, 55));
    }
    if (result.labels.size() > 12 || maxLabelLen > 6) {
        axisX->setLabelsAngle(-60);
        QFont labelFont = axisX->labelsFont();
        labelFont.setPointSize(7);
        axisX->setLabelsFont(labelFont);
        chart->setMargins(QMargins(50, 8, 8, 65));
    }
    chart->addAxis(axisX, Qt::AlignBottom);

    auto* axisY = new QValueAxis();
    if (!result.unit.isEmpty()) axisY->setTitleText(result.unit);
    chart->addAxis(axisY, Qt::AlignLeft);

    for (auto* s : chart->series()) {
        s->attachAxis(axisX);
        s->attachAxis(axisY);
    }

    chart->setAnimationOptions(QChart::SeriesAnimations);

    m_chart = chart;
    m_chartView = new QChartView(chart, this);
    setupChartView(m_chartView);
}

void ChartWidget::onLineSeriesHovered(const QPointF& point, bool state,
                                      QLineSeries* series,
                                      const QStringList& labels,
                                      const QString& unit)
{
    if (!series) return;

    if (state) {
        QString label;
        int idx = qRound(point.x());
        if (idx >= 0 && idx < labels.size())
            label = labels.at(idx);

        QString text = QString("%1: %2 %3")
                           .arg(label.isEmpty() ? QString::number(idx + 1) : label)
                           .arg(QString::number(point.y(), 'f', 2))
                           .arg(unit);
        QToolTip::showText(QCursor::pos(), text, this);
        highlightLineSeries(series, true);
    } else {
        QToolTip::hideText();
        highlightLineSeries(series, false);
    }
}

void ChartWidget::highlightLineSeries(QLineSeries* target, bool highlight)
{
    if (!m_chart || !target) return;

    for (auto* s : m_chart->series()) {
        auto* line = qobject_cast<QLineSeries*>(s);
        if (!line) continue;

        QPen pen = m_originalLinePens.value(line, line->pen());
        if (highlight) {
            if (line == target) {
                pen.setWidth(qMax(pen.width() + 2, 3));
                pen.setColor(pen.color().lighter(120));
            } else {
                QColor c = pen.color();
                c.setAlpha(80);
                pen.setColor(c);
            }
        }
        line->setPen(pen);
    }
}

void ChartWidget::resetLineSeriesStyle()
{
    if (!m_chart) return;
    for (auto* s : m_chart->series()) {
        auto* line = qobject_cast<QLineSeries*>(s);
        if (!line) continue;
        line->setPen(m_originalLinePens.value(line, line->pen()));
    }
}

// ----------------------------------------------------------------
// 柱状图
// ----------------------------------------------------------------
void ChartWidget::buildBarChart(const ChartResult& result)
{
    auto* chart = new QChart();
    chart->setTitle(result.title);
    chart->legend()->setVisible(result.seriesList.size() > 1);
    chart->setBackgroundBrush(Qt::white);
    chart->setPlotAreaBackgroundBrush(QColor("#fafafa"));
    chart->setPlotAreaBackgroundVisible(true);

    auto* series = new QBarSeries();
    for (const auto& s : result.seriesList) {
        auto* barSet = new QBarSet(s.name);
        for (double v : s.values) {
            *barSet << v;
        }
        series->append(barSet);

        connect(barSet, &QBarSet::hovered,
                this, [this, barSet, labels = result.labels, unit = result.unit]
                       (bool status, int index) {
                    onBarSetHovered(status, index, barSet, labels, unit);
                });
    }
    chart->addSeries(series);

    // 必须在 addSeries 之后保存颜色，此时主题色已应用
    for (auto* bs : series->barSets()) {
        m_originalBarColors.insert(bs, bs->color());
        m_originalBarBorderColors.insert(bs, bs->borderColor());
    }

    auto* axisX = new QBarCategoryAxis();
    axisX->append(result.labels);

    // 计算最大标签长度，动态调整字体大小和角度，避免截断为 "..."
    int maxLabelLen = 0;
    for (const QString& label : result.labels) {
        maxLabelLen = qMax(maxLabelLen, label.length());
    }
    QFont xFont = axisX->labelsFont();
    if (result.labels.size() > 6 || maxLabelLen > 4) {
        axisX->setLabelsAngle(-45);
        xFont.setPointSize(8);
        axisX->setLabelsFont(xFont);
        chart->setMargins(QMargins(50, 8, 8, 55));
    }
    if (result.labels.size() > 12 || maxLabelLen > 6) {
        axisX->setLabelsAngle(-60);
        xFont.setPointSize(7);
        axisX->setLabelsFont(xFont);
        chart->setMargins(QMargins(50, 8, 8, 65));
    }
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto* axisY = new QValueAxis();
    if (!result.unit.isEmpty()) axisY->setTitleText(result.unit);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chart->setAnimationOptions(QChart::SeriesAnimations);

    m_chart = chart;
    m_chartView = new QChartView(chart, this);
    setupChartView(m_chartView);
}

void ChartWidget::onBarSetHovered(bool status, int index, QBarSet* barSet,
                                  const QStringList& labels, const QString& unit)
{
    if (!barSet) return;

    if (status) {
        QString label;
        if (index >= 0 && index < labels.size())
            label = labels.at(index);

        double value = 0.0;
        if (index >= 0 && index < barSet->count())
            value = barSet->at(index);

        // 只显示省份名 + 数值，不显示系列名 "revenue"
        QString text = QString("%1: %2 %3")
                           .arg(label.isEmpty() ? QString::number(index + 1) : label)
                           .arg(QString::number(value, 'f', 2))
                           .arg(unit);
        QToolTip::showText(QCursor::pos(), text, this);
        highlightBarSet(barSet, true);
    } else {
        QToolTip::hideText();
        highlightBarSet(barSet, false);
    }
}

void ChartWidget::highlightBarSet(QBarSet* target, bool highlight)
{
    if (!target) return;

    QColor base = m_originalBarColors.value(target, target->color());
    if (highlight) {
        target->setColor(base.lighter(120));
        target->setBorderColor(base.darker(120));
    } else {
        target->setColor(base);
        target->setBorderColor(m_originalBarBorderColors.value(target, base));
    }
}

void ChartWidget::resetBarSetStyle()
{
    for (auto it = m_originalBarColors.begin(); it != m_originalBarColors.end(); ++it) {
        it.key()->setColor(it.value());
        it.key()->setBorderColor(m_originalBarBorderColors.value(it.key(), it.value()));
    }
}

// ----------------------------------------------------------------
// 饼图
// ----------------------------------------------------------------
void ChartWidget::buildPieChart(const ChartResult& result)
{
    auto* chart = new QChart();
    chart->setTitle(result.title);
    chart->setBackgroundBrush(Qt::white);
    chart->setPlotAreaBackgroundBrush(QColor("#fafafa"));
    chart->setPlotAreaBackgroundVisible(true);

    auto* series = new QPieSeries();
    if (!result.seriesList.isEmpty()) {
        const auto& s = result.seriesList.first();
        for (int i = 0; i < s.values.size() && i < result.labels.size(); ++i) {
            auto* slice = series->append(result.labels.at(i), s.values.at(i));
            slice->setLabelVisible(true);
            connect(slice, &QPieSlice::hovered,
                    this, [this, slice](bool state) {
                        onPieSliceHovered(state, slice);
                    });
        }
    }
    chart->addSeries(series);
    chart->legend()->setVisible(true);
    chart->setAnimationOptions(QChart::SeriesAnimations);

    m_chart = chart;
    m_chartView = new QChartView(chart, this);
    setupChartView(m_chartView);
}

void ChartWidget::onPieSliceHovered(bool state, QPieSlice* slice)
{
    if (!slice) return;

    if (state) {
        slice->setExploded(true);
        slice->setExplodeDistanceFactor(0.1);
        QString text = QString("%1\n%2: %3 %4")
                           .arg(slice->label())
                           .arg(tr("占比"))
                           .arg(QString::number(slice->percentage() * 100.0, 'f', 2))
                           .arg("%");
        QToolTip::showText(QCursor::pos(), text, this);
    } else {
        slice->setExploded(false);
        QToolTip::hideText();
    }
}

// ----------------------------------------------------------------
// 水平柱状图（排名场景）
// ----------------------------------------------------------------
void ChartWidget::buildHorizontalBarChart(const ChartResult& result)
{
    QStringList labels = result.labels;
    QVector<double> values;

    if (!result.seriesList.isEmpty()) {
        values = result.seriesList.first().values;
    }

    int dataCount = qMin(labels.size(), values.size());
    if (dataCount == 0) return;

    QStringList rankedLabels;
    for (int i = 0; i < dataCount; ++i) {
        rankedLabels.append(QString("%1. %2").arg(i + 1).arg(labels[i]));
    }

    QStringList reversedLabels = rankedLabels;
    QVector<double> reversedValues = values;
    std::reverse(reversedLabels.begin(), reversedLabels.end());
    std::reverse(reversedValues.begin(), reversedValues.end());

    auto* chart = new QChart();
    chart->setTitle(result.title);
    chart->legend()->setVisible(false);
    chart->setBackgroundBrush(Qt::white);
    chart->setPlotAreaBackgroundBrush(QColor("#fafafa"));
    chart->setPlotAreaBackgroundVisible(true);

    auto* series = new QHorizontalBarSeries();
    series->setBarWidth(0.95);

    auto* barSet = new QBarSet("");
    for (double v : reversedValues) {
        *barSet << v;
    }
    series->append(barSet);

    connect(barSet, &QBarSet::hovered,
            this, [this, barSet, labels = reversedLabels, unit = result.unit]
                   (bool status, int index) {
                onBarSetHovered(status, index, barSet, labels, unit);
            });

    chart->addSeries(series);

    m_originalBarColors.insert(barSet, barSet->color());
    m_originalBarBorderColors.insert(barSet, barSet->borderColor());

    auto* axisY = new QBarCategoryAxis();
    axisY->append(reversedLabels);

    QFont yFont = axisY->labelsFont();
    yFont.setPointSize(11);
    axisY->setLabelsFont(yFont);

    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    auto* axisX = new QValueAxis();
    if (!result.unit.isEmpty()) axisX->setTitleText(result.unit);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QFontMetrics fm(yFont);
    int maxLabelPx = 0;
    for (const QString& label : rankedLabels) {
        maxLabelPx = qMax(maxLabelPx, fm.horizontalAdvance(label));
    }
    int leftMargin = maxLabelPx + 30;
    int bottomMargin = 50;
    chart->setMargins(QMargins(leftMargin, 5, 20, bottomMargin));

    int rowHeight = 32;
    int minH = dataCount * rowHeight + 80;
    int minW = leftMargin + 600;

    m_chart = chart;
    m_chartView = new QChartView(chart, this);
    m_chartView->setMinimumHeight(minH);
    m_chartView->setMinimumWidth(minW);
    m_chartView->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    chart->setAnimationOptions(QChart::SeriesAnimations);

    auto* header = new QWidget(this);
    header->setStyleSheet(
        "QWidget { background: #ffffff; border-bottom: 2px solid #1e88e5; }"
    );
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(leftMargin, 10, 20, 10);
    headerLayout->setSpacing(0);

    auto* titleLabel = new QLabel(result.title, header);
    titleLabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #1e88e5;");
    titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    titleLabel->setAlignment(Qt::AlignCenter);
    headerLayout->addWidget(titleLabel);

    if (m_scrollArea) {
        m_layout->removeWidget(m_scrollArea);
        delete m_scrollArea;
        m_scrollArea = nullptr;
    }

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_scrollArea->setFixedHeight(600);
    m_scrollArea->setStyleSheet(
        "QScrollArea { border: 1px solid #e0e0e0; }"
        "QScrollBar:vertical { width: 8px; }"
        "QScrollBar::handle:vertical { background: #bdbdbd; border-radius: 4px; }"
    );

    auto* chartWrapper = new QWidget();
    auto* chartLayout = new QVBoxLayout(chartWrapper);
    chartLayout->setContentsMargins(0, 0, 0, 0);
    chartLayout->setSpacing(0);
    chartLayout->addWidget(m_chartView);

    m_scrollArea->setWidget(chartWrapper);

    setMinimumWidth(minW);
    setMaximumWidth(minW + 200);

    m_layout->addWidget(header);
    m_layout->addWidget(m_scrollArea);
}

// ----------------------------------------------------------------
// 仪表盘（自绘 paintEvent 模式，占位存储数据）
// ----------------------------------------------------------------
void ChartWidget::buildGaugeChart(const ChartResult& result)
{
    m_gaugeTitle = result.title;
    m_gaugeUnit  = result.unit;
    if (!result.seriesList.isEmpty() && !result.seriesList.first().values.isEmpty()) {
        m_gaugeValue = result.seriesList.first().values.first();
    }
    setMinimumHeight(260);
    setMinimumWidth(400);
    update();
}

// ----------------------------------------------------------------
// paintEvent：仅用于 Gauge 自绘
// ----------------------------------------------------------------
void ChartWidget::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);

    // 只有 Gauge 且无 QChartView 时才自绘
    if (m_chartView || m_gaugeTitle.isEmpty()) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int w = width();
    const int h = height();
    const int cx = w / 2;
    const int cy = h / 2 + 20;
    const int radius = qMin(w, h) / 2 - 30;

    // 背景弧（灰色）
    painter.setPen(QPen(QColor(0xE5E7EB), 16, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(cx - radius, cy - radius, radius * 2, radius * 2, 220 * 16, -260 * 16);

    // 进度弧（蓝色）
    double ratio = qBound(0.0, m_gaugeValue / 100.0, 1.0);
    painter.setPen(QPen(QColor(0x2563EB), 16, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(cx - radius, cy - radius, radius * 2, radius * 2,
                    220 * 16, static_cast<int>(-260 * 16 * ratio));

    // 数值文字
    QFont valFont("Arial", 24, QFont::Bold);
    painter.setFont(valFont);
    painter.setPen(QColor(0x1F2937));
    painter.drawText(QRect(cx - 60, cy - 30, 120, 40),
                     Qt::AlignCenter,
                     QString::number(m_gaugeValue, 'f', 1) + m_gaugeUnit);

    // 标题
    QFont titleFont("Arial", 10);
    painter.setFont(titleFont);
    painter.setPen(QColor(0x6B7280));
    painter.drawText(QRect(cx - 100, cy + 20, 200, 24),
                     Qt::AlignCenter, m_gaugeTitle);
}

void ChartWidget::applyAnnotations(const ChartResult& /*result*/)
{
    // 一期暂不实现图表内标注，由外层气泡文字替代
}
