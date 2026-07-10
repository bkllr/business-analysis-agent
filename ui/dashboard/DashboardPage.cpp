#include "DashboardPage.h"
#include "../analysis/TrendChart.h"
#include <QJsonArray>
#include <QScrollBar>
#include <QTimer>
#include <QFrame>
#include <QShowEvent>

// ============================================================
// KpiCard 实现
// ============================================================
KpiCard::KpiCard(const QString& title, const QString& value,
                 const QString& unit, double changeRate, QWidget* parent)
    : QWidget(parent)
{
    setObjectName("kpiCard");
    setMinimumSize(175, 110);
    setMaximumHeight(130);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(6);

    auto* titleLbl = new QLabel(title, this);
    titleLbl->setObjectName("cardLabel");
    layout->addWidget(titleLbl);

    m_valueLabel = new QLabel(value + " " + unit, this);
    m_valueLabel->setObjectName("kpiValue");
    m_valueLabel->setStyleSheet("font-size:22px; font-weight:bold; color:#1F2937;");
    layout->addWidget(m_valueLabel);

    m_changeLabel = new QLabel(this);
    m_changeLabel->setObjectName("kpiChange");
    update(value, changeRate);
    layout->addWidget(m_changeLabel);
}

void KpiCard::update(const QString& value, double changeRate)
{
    m_valueLabel->setText(value);
    QString arrow  = changeRate >= 0 ? "▲ " : "▼ ";
    QString color  = changeRate >= 0 ? "#10B981" : "#EF4444";
    m_changeLabel->setText(arrow + QString::number(qAbs(changeRate), 'f', 1) + "%");
    m_changeLabel->setStyleSheet(
        QString("font-size:13px; font-weight:600; color:%1;").arg(color));
}

// ============================================================
// DashboardPage 实现
// ============================================================
DashboardPage::DashboardPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();

    connect(m_apiClient, &IApiClient::analyzeFinished,
            this, &DashboardPage::onAnalyzeFinished);
    connect(m_apiClient, &IApiClient::forecastFinished,
            this, &DashboardPage::onForecastFinished);
}

void DashboardPage::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 标题栏 ----
    auto* titleBar = new QWidget(this);
    titleBar->setFixedHeight(48);
    titleBar->setObjectName("pageHeader");
    auto* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(24, 0, 24, 0);
    auto* titleLabel = new QLabel("🏠 首页概览", titleBar);
    titleLabel->setObjectName("pageTitle");
    tl->addWidget(titleLabel);
    tl->addStretch();
    m_loadingLabel = new QLabel("加载中...", titleBar);
    m_loadingLabel->setObjectName("hintText");
    m_loadingLabel->setVisible(false);
    tl->addWidget(m_loadingLabel);
    mainLayout->addWidget(titleBar);

    // ---- 内容滚动区 ----
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* content = new QWidget();
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(24, 20, 24, 20);
    contentLayout->setSpacing(24);

    // KPI 卡片（流式弹性布局，自动换行）
    auto* kpiSection = new QWidget(content);
    m_kpiGrid = new QGridLayout(kpiSection);
    m_kpiGrid->setContentsMargins(0, 0, 0, 0);
    m_kpiGrid->setSpacing(12);

    // 预置占位卡片
    struct KpiDef { QString title; QString unit; };
    QList<KpiDef> kpis = {
        {"营业收入",  "亿元"},
        {"利润总额",  "亿元"},
        {"用户数",    "万户"},
        {"ARPU值",   "元/月"},
        {"4G渗透率", "%"},
        {"投诉处理率","%"},
    };

    int cols = 3;
    for (int i = 0; i < kpis.size(); ++i) {
        auto* card = new KpiCard(kpis[i].title, "--", kpis[i].unit, 0.0, kpiSection);
        m_kpiGrid->addWidget(card, i / cols, i % cols);
    }
    // 每列等比拉伸
    for (int c = 0; c < cols; ++c) {
        m_kpiGrid->setColumnStretch(c, 1);
    }
    contentLayout->addWidget(kpiSection);

    // 趋势图区域
    auto* trendSection = new QWidget(content);
    trendSection->setObjectName("cardSection");
    auto* trendLayout = new QVBoxLayout(trendSection);
    trendLayout->setContentsMargins(16, 12, 16, 12);

    auto* trendTitle = new QLabel("营收趋势预警（实际 vs 预测）", trendSection);
    trendTitle->setObjectName("sectionTitle");
    trendLayout->addWidget(trendTitle);

    m_trendChart = new TrendChart(trendSection);
    trendLayout->addWidget(m_trendChart);
    contentLayout->addWidget(trendSection);

    contentLayout->addStretch();
    scroll->setWidget(content);
    mainLayout->addWidget(scroll, 1);
}

void DashboardPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        loadData();
    }
}

void DashboardPage::loadData()
{
    m_loadingLabel->setVisible(true);

    // 为每个KPI请求同比分析
    QList<KpiReq> reqs = {
        {"revenue",       0, 0, "亿元"},
        {"net_profit",    0, 1, "亿元"},
        {"user_count",    0, 2, "万户"},
        {"arpu",          1, 0, "元/月"},
        {"5g_penetration",1, 1, "%"},
        {"complaint_count",1,2, "件"},
    };
    m_pendingRequests = reqs.size();
    m_kpiRequests = reqs;
    for (const auto& r : reqs) {
        m_apiClient->analyze(r.code, "yoy", "2024-06");
    }
    m_apiClient->forecast("revenue", "2024-06");
}

void DashboardPage::refresh()
{
    loadData();
}

void DashboardPage::onAnalyzeFinished(const ApiResponse& response)
{
    if (m_pendingRequests <= 0) return;
    m_pendingRequests--;

    if (m_pendingRequests == 0) {
        m_loadingLabel->setVisible(false);
    }

    if (!response.isSuccess()) return;

    AnalysisResult result = AnalysisResult::fromJson(response.data);

    // 根据 type 判断是哪个指标的响应，更新对应 KPI 卡片
    QString indicatorCode;
    if (response.data.contains("type")) {
        // 从 chart title 或 items 中推断指标（简化：按请求顺序匹配）
        int idx = m_kpiRequests.size() - m_pendingRequests - 1;
        if (idx >= 0 && idx < m_kpiRequests.size()) {
            const auto& req = m_kpiRequests[idx];
            if (!result.items.isEmpty()) {
                const auto& item = result.items.first();
                QString valStr = QString::number(item.current, 'f', 2) + " " + req.unit;
                if (auto* w = m_kpiGrid->itemAtPosition(req.row, req.col)) {
                    if (auto* card = qobject_cast<KpiCard*>(w->widget())) {
                        card->update(valStr, item.changeRate);
                    }
                }
            }
        }
    }

}

void DashboardPage::onForecastFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) return;

    AnalysisResult result = AnalysisResult::fromJson(response.data);
    if (!result.items.isEmpty()) {
        m_trendChart->setData(result);
    }
}
