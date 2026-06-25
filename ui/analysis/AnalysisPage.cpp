#include "AnalysisPage.h"
#include "AnalysisCard.h"
#include "TrendChart.h"
#include "RankingTable.h"
#include "../common/FlowLayout.h"
#include <QJsonArray>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QScrollBar>
#include <QFrame>
#include <QShowEvent>
#include <QMap>
#include <QVector>
#include <QPair>

// 省份/城市代码 → 中文名映射
static QString codeToName(const QString& code, const QString& currentProvince = "")
{
    // 省份映射
    static const QMap<QString, QString> provinceMap = {
        {"GD", "广东"}, {"JS", "江苏"}, {"ZJ", "浙江"}, {"SC", "四川"},
        {"SD", "山东"}, {"BJ", "北京"}, {"SH", "上海"}, {"TJ", "天津"},
        {"CQ", "重庆"}, {"HB", "湖北"}, {"HN", "湖南"}, {"HA", "河南"},
        {"HE", "河北"}, {"SX", "山西"}, {"SN", "陕西"}, {"GS", "甘肃"},
        {"QH", "青海"}, {"AH", "安徽"}, {"FJ", "福建"}, {"JX", "江西"},
        {"LN", "辽宁"}, {"JL", "吉林"}, {"HL", "黑龙江"}, {"NM", "内蒙古"},
        {"NX", "宁夏"}, {"XJ", "新疆"}, {"XZ", "西藏"}, {"GX", "广西"},
        {"HI", "海南"}, {"YN", "云南"}, {"GZ", "贵州"},
    };
    // 城市映射
    static const QMap<QString, QMap<QString, QString>> cityMap = {
        {"GD", {{"GZ", "广州"}, {"SZG", "深圳"}, {"DG", "东莞"}, {"FS", "佛山"}, {"ZH", "珠海"}}},
        {"JS", {{"NJ", "南京"}, {"SZ", "苏州"}, {"WX", "无锡"}, {"CZ", "常州"}, {"NT", "南通"}}},
        {"ZJ", {{"HZ", "杭州"}, {"NB", "宁波"}, {"WZ", "温州"}, {"JXZ", "嘉兴"}, {"SXZ", "绍兴"}}},
        {"SC", {{"CD", "成都"}, {"MY", "绵阳"}, {"DY", "德阳"}, {"YB", "宜宾"}}},
        {"SD", {{"JNS", "济南"}, {"QD", "青岛"}, {"YTS", "烟台"}, {"WFS", "潍坊"}}},
    };
    // 优先查找城市（如果有省份上下文）
    if (!currentProvince.isEmpty() && cityMap.contains(currentProvince)) {
        const auto& cities = cityMap[currentProvince];
        if (cities.contains(code)) return cities[code];
    }
    // 再查省份
    if (provinceMap.contains(code)) return provinceMap[code];
    return code;
}

AnalysisPage::AnalysisPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();

    connect(m_apiClient, &IApiClient::analyzeFinished,
            this, &AnalysisPage::onAnalyzeFinished);
    connect(m_apiClient, &IApiClient::indicatorsFinished,
            this, &AnalysisPage::onIndicatorsFinished);
    connect(m_apiClient, &IApiClient::rootCauseFinished,
            this, &AnalysisPage::onRootCauseFinished);
    connect(m_apiClient, &IApiClient::topicAnalysisFinished,
            this, &AnalysisPage::onTopicAnalysisFinished);
}

void AnalysisPage::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 页面标题 ----
    auto* titleBar = new QWidget(this);
    titleBar->setFixedHeight(48);
    titleBar->setObjectName("pageHeader");
    auto* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(24, 0, 24, 0);
    auto* titleLabel = new QLabel("📈 智能分析", titleBar);
    titleLabel->setObjectName("pageTitle");
    tl->addWidget(titleLabel);
    tl->addStretch();
    mainLayout->addWidget(titleBar);

    // ---- 工具栏（两行布局：筛选 + 操作）----
    auto* toolbar = new QWidget(this);
    toolbar->setObjectName("analysisToolbar");
    toolbar->setMinimumHeight(80);
    auto* tbMainLayout = new QVBoxLayout(toolbar);
    tbMainLayout->setContentsMargins(16, 6, 16, 6);
    tbMainLayout->setSpacing(4);

    // 第一行：筛选条件
    auto* filterRow = new QWidget(toolbar);
    auto* filterLayout = new QHBoxLayout(filterRow);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(6);

    filterLayout->addWidget(new QLabel("指标：", filterRow));

    m_indicatorCombo = new QComboBox(filterRow);
    m_indicatorCombo->setFixedWidth(140);
    m_indicatorCombo->addItem("（加载中...）", "");
    filterLayout->addWidget(m_indicatorCombo);

    filterLayout->addWidget(new QLabel("时间：", filterRow));

    m_periodCombo = new QComboBox(filterRow);
    m_periodCombo->setFixedWidth(95);
    // 数据库中有数据的时间段（2023-01 ~ 2024-06）
    for (int y = 2023; y <= 2024; ++y) {
        int maxM = (y == 2024) ? 6 : 6;
        for (int m = 1; m <= maxM; ++m) {
            m_periodCombo->addItem(QString("%1-%2").arg(y).arg(m, 2, 10, QChar('0')));
        }
    }
    // 默认选中最新月份（2024-06）
    m_periodCombo->setCurrentIndex(m_periodCombo->count() - 1);
    filterLayout->addWidget(m_periodCombo);

    filterLayout->addWidget(new QLabel("省份：", filterRow));
    m_provinceCombo = new QComboBox(filterRow);
    m_provinceCombo->setFixedWidth(75);
    m_provinceCombo->addItem("全国", "");
    m_provinceCombo->addItem("广东", "GD");
    m_provinceCombo->addItem("江苏", "JS");
    m_provinceCombo->addItem("浙江", "ZJ");
    m_provinceCombo->addItem("四川", "SC");
    m_provinceCombo->addItem("山东", "SD");
    m_provinceCombo->addItem("北京", "BJ");
    m_provinceCombo->addItem("上海", "SH");
    filterLayout->addWidget(m_provinceCombo);

    filterLayout->addWidget(new QLabel("地市：", filterRow));
    m_cityCombo = new QComboBox(filterRow);
    m_cityCombo->setFixedWidth(85);
    m_cityCombo->addItem("全部", "");
    m_cityCombo->setEnabled(false);
    filterLayout->addWidget(m_cityCombo);

    filterLayout->addStretch();
    tbMainLayout->addWidget(filterRow);

    // 省份变化时更新地市列表
    connect(m_provinceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        QString prov = m_provinceCombo->currentData().toString();
        updateCityCombo(prov);
    });

    // 第二行：分析类型 + 操作按钮
    auto* actionRow = new QWidget(toolbar);
    auto* tbLayout = new QHBoxLayout(actionRow);
    tbLayout->setContentsMargins(0, 0, 0, 0);
    tbLayout->setSpacing(6);

    tbLayout->addWidget(new QLabel("分析类型：", actionRow));

    // 分析类型按钮组
    auto makeTypeBtn = [&](const QString& label, const QString& type) {
        auto* btn = new QPushButton(label, actionRow);
        btn->setObjectName(type == m_currentType ? "btnPrimary" : "btnSecondary");
        btn->setFixedHeight(28);
        btn->setMinimumWidth(48);
        btn->setCheckable(true);
        btn->setChecked(type == m_currentType);
        connect(btn, &QPushButton::clicked, this, [this, type]() {
            onAnalysisTypeChanged(type);
        });
        return btn;
    };

    m_yoyBtn   = makeTypeBtn("同比", "yoy");
    m_momBtn   = makeTypeBtn("环比", "mom");
    m_trendBtn = makeTypeBtn("趋势", "trend");
    m_rankBtn  = makeTypeBtn("排名", "ranking");
    m_anomalyBtn = makeTypeBtn("异常", "anomaly");
    m_rootCauseBtn = makeTypeBtn("根因", "root_cause");

    tbLayout->addWidget(m_yoyBtn);
    tbLayout->addWidget(m_momBtn);
    tbLayout->addWidget(m_trendBtn);
    tbLayout->addWidget(m_rankBtn);
    tbLayout->addWidget(m_anomalyBtn);
    tbLayout->addWidget(m_rootCauseBtn);

    // P1-2: 专题选择
    auto* topicLabel = new QLabel("专题：", actionRow);
    tbLayout->addWidget(topicLabel);
    m_topicCombo = new QComboBox(actionRow);
    m_topicCombo->setFixedWidth(140);
    m_topicCombo->addItem("（无）", "");
    m_topicCombo->setEnabled(false);
    tbLayout->addWidget(m_topicCombo);

    tbLayout->addStretch();

    m_analyzeBtn = new QPushButton("开始分析", actionRow);
    m_analyzeBtn->setObjectName("btnPrimary");
    m_analyzeBtn->setFixedHeight(28);
    connect(m_analyzeBtn, &QPushButton::clicked, this, &AnalysisPage::onAnalyzeClicked);
    tbLayout->addWidget(m_analyzeBtn);

    m_loadingLabel = new QLabel("分析中...", actionRow);
    m_loadingLabel->setObjectName("hintText");
    m_loadingLabel->setVisible(false);
    tbLayout->addWidget(m_loadingLabel);

    tbMainLayout->addWidget(actionRow);
    mainLayout->addWidget(toolbar);

    // 分割线
    auto* line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setObjectName("separator");
    mainLayout->addWidget(line);

    // ---- 结果区 ----
    m_resultScroll = new QScrollArea(this);
    m_resultScroll->setWidgetResizable(true);
    m_resultScroll->setFrameShape(QFrame::NoFrame);

    m_resultContent = new QWidget();
    m_resultLayout = new QVBoxLayout(m_resultContent);
    m_resultLayout->setContentsMargins(24, 16, 24, 16);
    m_resultLayout->setSpacing(16);

    // 空状态提示
    m_emptyHint = new QLabel("请选择指标和分析类型，点击「开始分析」", m_resultContent);
    m_emptyHint->setObjectName("emptyHint");
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_resultLayout->addWidget(m_emptyHint);
    m_resultLayout->addStretch();

    // 趋势图（初始隐藏）
    m_trendChart = new TrendChart(m_resultContent);
    m_trendChart->setVisible(false);
    m_resultLayout->insertWidget(0, m_trendChart);

    // 排名表（初始隐藏）
    m_rankingTable = new RankingTable(m_resultContent);
    m_rankingTable->setVisible(false);
    m_resultLayout->insertWidget(0, m_rankingTable);

    m_resultScroll->setWidget(m_resultContent);
    mainLayout->addWidget(m_resultScroll, 1);
}

void AnalysisPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        loadIndicators();
        loadTopics();
    }
}

void AnalysisPage::loadIndicators()
{
    m_apiClient->getIndicators();
}

void AnalysisPage::onIndicatorsFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) return;

    m_indicatorCombo->clear();
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        QJsonObject obj = v.toObject();
        m_indicatorCombo->addItem(obj["name"].toString(), obj["code"].toString());
    }

    if (m_indicatorCombo->count() == 0) {
        m_indicatorCombo->addItem("（无指标）", "");
    }
}

void AnalysisPage::onAnalysisTypeChanged(const QString& type)
{
    m_currentType = type;

    // 更新按钮样式
    auto setActive = [](QPushButton* btn, bool active) {
        btn->setObjectName(active ? "btnPrimary" : "btnSecondary");
        btn->setChecked(active);
        // 强制刷新样式
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    };
    setActive(m_yoyBtn,   type == "yoy");
    setActive(m_momBtn,   type == "mom");
    setActive(m_trendBtn, type == "trend");
    setActive(m_rankBtn,  type == "ranking");
    setActive(m_anomalyBtn, type == "anomaly");
    setActive(m_rootCauseBtn, type == "root_cause");

    // 切换类型时自动触发分析（如果已有指标）
    if (!m_indicatorCombo->currentData().toString().isEmpty()) {
        onAnalyzeClicked();
    }
}

void AnalysisPage::updateCityCombo(const QString& provinceCode)
{
    m_cityCombo->clear();
    m_cityCombo->addItem("全部", "");

    // 省份-城市映射表
    static const QMap<QString, QVector<QPair<QString, QString>>> cityMap = {
        {"GD", {{"广州", "GZ"}, {"深圳", "SZG"}, {"东莞", "DG"}, {"佛山", "FS"}, {"珠海", "ZH"}}},
        {"JS", {{"南京", "NJ"}, {"苏州", "SZ"}, {"无锡", "WX"}, {"常州", "CZ"}, {"南通", "NT"}}},
        {"ZJ", {{"杭州", "HZ"}, {"宁波", "NB"}, {"温州", "WZ"}, {"嘉兴", "JXZ"}, {"绍兴", "SXZ"}}},
        {"SC", {{"成都", "CD"}, {"绵阳", "MY"}, {"德阳", "DY"}, {"宜宾", "YB"}}},
        {"SD", {{"济南", "JNS"}, {"青岛", "QD"}, {"烟台", "YTS"}, {"潍坊", "WFS"}}},
    };

    if (cityMap.contains(provinceCode)) {
        m_cityCombo->setEnabled(true);
        for (const auto& city : cityMap[provinceCode]) {
            m_cityCombo->addItem(city.first, city.second);
        }
    } else {
        m_cityCombo->setEnabled(false);
    }
}

void AnalysisPage::onAnalyzeClicked()
{
    if (m_isLoading) return;
    if (m_indicatorCombo->currentData().toString().isEmpty()) return;

    const QString code   = m_indicatorCombo->currentData().toString();
    const QString period = m_periodCombo->currentText();
    const QString province = m_provinceCombo->currentData().toString();
    const QString city = m_cityCombo->currentData().toString();

    clearResults();
    setLoading(true);

    // P1-1: 根因分析
    if (m_currentType == "root_cause") {
        m_apiClient->analyzeRootCause(code, period, province);
        return;
    }

    // P1-2: 专题分析
    QString topicCode = m_topicCombo->currentData().toString();
    if (!topicCode.isEmpty()) {
        m_apiClient->analyzeTopic(topicCode, period, province);
        return;
    }

    m_apiClient->analyze(code, m_currentType, period, province, city);
}

void AnalysisPage::onAnalyzeFinished(const ApiResponse& response)
{
    // 页面不可见时忽略信号（避免被 Dashboard 的请求干扰）
    if (!isVisible()) return;

    setLoading(false);

    if (!response.isSuccess()) {
        auto* errLabel = new QLabel("分析失败：" + response.message, m_resultContent);
        errLabel->setObjectName("errorText");
        m_resultLayout->insertWidget(0, errLabel);
        return;
    }

    AnalysisResult result = AnalysisResult::fromJson(response.data);

    if (m_currentType == "trend") {
        showTrendResult(result);
    } else if (m_currentType == "root_cause") {
        showRootCauseResult(response.data);
    } else if (m_currentType == "ranking" || m_currentType == "anomaly") {
        showRankingResult(result);
    } else {
        showYoYResult(result);
    }
}

void AnalysisPage::showYoYResult(const AnalysisResult& result)
{
    const QString prov = m_provinceCombo->currentData().toString();

    // 流式布局显示卡片（自动换行）
    auto* cardRow = new QWidget(m_resultContent);
    cardRow->setObjectName("cardRow");
    auto* cardLayout = new FlowLayout(cardRow, 0, 12, 12);

    for (auto item : result.items) {
        item.label = codeToName(item.label, prov);
        auto* card = new AnalysisCard(item, result.unit, cardRow);
        cardLayout->addWidget(card);
    }

    m_resultLayout->insertWidget(0, cardRow);

    // 标题
    auto* titleLbl = new QLabel(result.title, m_resultContent);
    titleLbl->setObjectName("sectionTitle");
    m_resultLayout->insertWidget(0, titleLbl);
}

void AnalysisPage::showTrendResult(const AnalysisResult& result)
{
    m_trendChart->setData(result);
    m_trendChart->setVisible(true);
}

void AnalysisPage::showRankingResult(const AnalysisResult& result)
{
    const QString prov = m_provinceCombo->currentData().toString();
    // 转换标签为中文名
    AnalysisResult namedResult = result;
    for (auto& item : namedResult.items) {
        item.label = codeToName(item.label, prov);
    }
    m_rankingTable->setData(namedResult);
    m_rankingTable->setVisible(true);
}

void AnalysisPage::clearResults()
{
    m_trendChart->clear();
    m_trendChart->setVisible(false);
    m_rankingTable->clear();
    m_rankingTable->setVisible(false);
    if (m_rootCauseTable) {
        m_rootCauseTable->setVisible(false);
    }

    // 保留 m_emptyHint、m_trendChart、m_rankingTable，清理其他动态卡片
    QList<QLayoutItem*> toRemove;
    for (int i = 0; i < m_resultLayout->count(); ++i) {
        auto* it = m_resultLayout->itemAt(i);
        if (!it) continue;
        QWidget* w = it->widget();
        if (w && w != m_trendChart && w != m_rankingTable && w != m_rootCauseTable && w != m_emptyHint) {
            toRemove << it;
        }
    }
    for (auto* it : toRemove) {
        m_resultLayout->removeItem(it);
        if (it->widget()) it->widget()->deleteLater();
        delete it;
    }
}

void AnalysisPage::setLoading(bool loading)
{
    m_isLoading = loading;
    m_analyzeBtn->setEnabled(!loading);
    m_loadingLabel->setVisible(loading);
}


// ============================================================
// P1-1: 根因关联分析
// ============================================================
void AnalysisPage::onRootCauseClicked()
{
    onAnalysisTypeChanged("root_cause");
}

void AnalysisPage::onRootCauseFinished(const ApiResponse& response)
{
    if (!isVisible()) return;
    setLoading(false);
    if (!response.isSuccess()) {
        auto* errLabel = new QLabel("根因分析失败：" + response.message, m_resultContent);
        errLabel->setObjectName("errorText");
        m_resultLayout->insertWidget(0, errLabel);
        return;
    }
    showRootCauseResult(response.data);
}

void AnalysisPage::showRootCauseResult(const QJsonObject& data)
{
    // 创建或复用表格
    if (!m_rootCauseTable) {
        m_rootCauseTable = new QTableWidget(m_resultContent);
        m_rootCauseTable->setObjectName("dataTable");
        m_rootCauseTable->horizontalHeader()->setStretchLastSection(true);
        m_resultLayout->insertWidget(0, m_rootCauseTable);
    }
    m_rootCauseTable->setVisible(true);

    // 异常检测结果
    bool anomaly = data["anomaly_detected"].toBool();
    auto* titleLbl = new QLabel(anomaly
        ? QStringLiteral("⚠️ 检测到异常 - %1").arg(data["summary"].toString())
        : QStringLiteral("✅ 未检测到明显异常"),
        m_resultContent);
    titleLbl->setObjectName("sectionTitle");
    m_resultLayout->insertWidget(0, titleLbl);

    // 根因列表
    QJsonArray causes = data["root_causes"].toArray();
    if (causes.isEmpty()) {
        auto* hint = new QLabel("未发现关联根因", m_resultContent);
        hint->setObjectName("emptyHint");
        hint->setAlignment(Qt::AlignCenter);
        m_resultLayout->insertWidget(0, hint);
        return;
    }

    m_rootCauseTable->setColumnCount(4);
    m_rootCauseTable->setRowCount(causes.size());
    m_rootCauseTable->setHorizontalHeaderLabels({"指标名称", "关联得分", "变动方向", "说明"});

    for (int i = 0; i < causes.size(); ++i) {
        QJsonObject item = causes[i].toObject();
        m_rootCauseTable->setItem(i, 0, new QTableWidgetItem(item["indicator_name"].toString()));
        auto* scoreItem = new QTableWidgetItem(QString::number(item["score"].toDouble(), 'f', 2));
        scoreItem->setTextAlignment(Qt::AlignCenter);
        m_rootCauseTable->setItem(i, 1, scoreItem);
        m_rootCauseTable->setItem(i, 2, new QTableWidgetItem(item["direction"].toString()));
        m_rootCauseTable->setItem(i, 3, new QTableWidgetItem(item["description"].toString()));
    }

    m_rootCauseTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_rootCauseTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_rootCauseTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_rootCauseTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
}

// ============================================================
// P1-2: 专题分析
// ============================================================
void AnalysisPage::onTopicSelected()
{
    // 选中专题后自动触发分析
    if (m_topicCombo->currentData().toString().isEmpty()) return;
    onAnalyzeClicked();
}

void AnalysisPage::onTopicAnalysisFinished(const ApiResponse& response)
{
    if (!isVisible()) return;
    setLoading(false);
    if (!response.isSuccess()) return;

    QJsonObject data = response.data;

    // 判断是加载列表还是分析结果
    if (data.contains("items")) {
        // getTopics 响应：填充专题下拉框
        m_topicCombo->clear();
        m_topicCombo->addItem("（无）", "");
        QJsonArray items = data["items"].toArray();
        for (const auto& v : items) {
            QJsonObject obj = v.toObject();
            m_topicCombo->addItem(obj["name"].toString(), obj["code"].toString());
        }
        m_topicCombo->setEnabled(items.size() > 0);
        return;
    }

    // analyzeTopic 响应：渲染专题分析结果
    QString title = data["title"].toString();
    QJsonArray sections = data["sections"].toArray();

    auto* titleLbl = new QLabel(QString::fromUtf8("\U0001F4CA %1").arg(title), m_resultContent);
    titleLbl->setObjectName("sectionTitle");
    m_resultLayout->insertWidget(0, titleLbl);

    for (const auto& s : sections) {
        QJsonObject sec = s.toObject();
        AnalysisResult result = AnalysisResult::fromJson(sec);

        auto* secTitle = new QLabel(result.title, m_resultContent);
        secTitle->setObjectName("subTitle");
        m_resultLayout->insertWidget(1, secTitle);

        if (result.type == Constants::AnalysisType::Ranking || result.type == Constants::AnalysisType::Anomaly) {
            showRankingResult(result);
        } else if (result.type == Constants::AnalysisType::Trend) {
            showTrendResult(result);
        } else {
            showYoYResult(result);
        }
    }
}

// P1-2: 加载专题列表（在 loadIndicators 之后调用）
void AnalysisPage::loadTopics()
{
    m_apiClient->getTopics();
}
