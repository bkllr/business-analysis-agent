#include "AssetCatalogWidget.h"
#include <QFrame>
#include <QGridLayout>

// ============================================================
// 构造 & UI 初始化
// ============================================================
AssetCatalogWidget::AssetCatalogWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void AssetCatalogWidget::setupUi()
{
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // 摘要栏
    auto* summaryBar = new QWidget(this);
    summaryBar->setObjectName("pageHeader");
    summaryBar->setFixedHeight(40);
    auto* sl = new QHBoxLayout(summaryBar);
    sl->setContentsMargins(20, 0, 20, 0);

    m_summaryLabel = new QLabel("数据资产目录", summaryBar);
    m_summaryLabel->setObjectName("pageTitle");
    sl->addWidget(m_summaryLabel);
    sl->addStretch();

    outerLayout->addWidget(summaryBar);

    // 滚动区域
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_scrollContent = new QWidget();
    m_scrollContent->setObjectName("catalogContent");
    m_contentLayout = new QVBoxLayout(m_scrollContent);
    m_contentLayout->setContentsMargins(20, 12, 20, 24);
    m_contentLayout->setSpacing(16);

    // 空态提示
    m_emptyHint = new QLabel("暂无数据资产", m_scrollContent);
    m_emptyHint->setObjectName("emptyHint");
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->hide();
    m_contentLayout->addWidget(m_emptyHint);

    m_contentLayout->addStretch();
    m_scrollArea->setWidget(m_scrollContent);
    outerLayout->addWidget(m_scrollArea, 1);
}

// ============================================================
// 加载目录数据
// ============================================================
void AssetCatalogWidget::loadCatalog(const QJsonObject& data)
{
    clear();

    QJsonArray catalog = data["catalog"].toArray();
    int totalCategories = data["total_categories"].toInt(0);
    int totalIndicators = data["total_indicators"].toInt(0);

    m_summaryLabel->setText(
        QString("数据资产目录 · %1 个主题 · %2 个指标")
            .arg(totalCategories).arg(totalIndicators));

    if (catalog.isEmpty()) {
        m_emptyHint->show();
        return;
    }
    m_emptyHint->hide();

    // 移除末尾 stretch，后面再加回来
    QLayoutItem* stretch = m_contentLayout->takeAt(m_contentLayout->count() - 1);
    delete stretch;

    for (const auto& catVal : catalog) {
        QJsonObject cat = catVal.toObject();
        QWidget* section = createCategorySection(cat);
        m_contentLayout->addWidget(section);
    }

    m_contentLayout->addStretch();
}

void AssetCatalogWidget::clear()
{
    // 安全清空：保留 m_emptyHint + stretch，删除中间的动态内容
    int count = m_contentLayout->count();
    // 从后往前删除，跳过 index 0 (m_emptyHint) 和最后一个 (stretch)
    for (int i = count - 2; i >= 1; --i) {
        QLayoutItem* item = m_contentLayout->takeAt(i);
        if (item->widget() && item->widget() != m_emptyHint) {
            delete item->widget();
        }
        delete item;
    }
    m_summaryLabel->setText("数据资产目录");
    m_emptyHint->hide();
}

// ============================================================
// 创建分类区块
// ============================================================
QWidget* AssetCatalogWidget::createCategorySection(const QJsonObject& category)
{
    QString catName = category["category_name"].toString();
    QJsonArray indicators = category["indicators"].toArray();

    auto* section = new QWidget();
    section->setObjectName("cardPanel");

    auto* layout = new QVBoxLayout(section);
    layout->setContentsMargins(16, 12, 16, 16);
    layout->setSpacing(10);

    // 分类标题
    auto* header = new QLabel(
        QString("%1  (%2 个指标)")
            .arg(catName)
            .arg(indicators.size()),
        section);
    header->setObjectName("sectionTitle");
    layout->addWidget(header);

    // 分隔线
    auto* sep = new QFrame(section);
    sep->setFrameShape(QFrame::HLine);
    sep->setObjectName("separator");
    layout->addWidget(sep);

    // 指标卡片网格（每行最多3个）
    auto* grid = new QGridLayout();
    grid->setSpacing(10);

    for (int i = 0; i < indicators.size(); ++i) {
        QJsonObject ind = indicators[i].toObject();
        QWidget* card = createIndicatorCard(ind);
        int row = i / 3;
        int col = i % 3;
        grid->addWidget(card, row, col);
    }

    layout->addLayout(grid);
    return section;
}

// ============================================================
// 创建指标卡片
// ============================================================
QWidget* AssetCatalogWidget::createIndicatorCard(const QJsonObject& ind)
{
    QString name         = ind["name"].toString();
    QString code         = ind["code"].toString();
    QString unit         = ind["unit"].toString();
    QString sourceDesc   = ind["source_desc"].toString();
    int     recordCount  = ind["record_count"].toInt(0);
    QString latestPeriod = ind["latest_period"].toString();
    QString dataStatus   = ind["data_status"].toString();

    auto* card = new QWidget();
    card->setObjectName("analysisCard");
    card->setMinimumWidth(200);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(6);

    // 第一行：指标名称 + 数据状态徽章
    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(8);

    auto* nameLabel = new QLabel(name, card);
    nameLabel->setObjectName("labelTitle");
    nameLabel->setWordWrap(true);
    topRow->addWidget(nameLabel);
    topRow->addStretch();

    // 状态徽章
    auto* badge = new QLabel(dataStatus, card);
    badge->setFixedHeight(22);
    badge->setContentsMargins(8, 2, 8, 2);
    if (dataStatus == "最新") {
        badge->setObjectName("statusActive");
        badge->setStyleSheet(
            "background:#d1fae5; color:#065f46; border-radius:10px; "
            "font-size:11px; font-weight:600; padding:2px 8px;");
    } else if (dataStatus == "T+1") {
        badge->setStyleSheet(
            "background:#fef3c7; color:#92400e; border-radius:10px; "
            "font-size:11px; font-weight:600; padding:2px 8px;");
    } else if (dataStatus.startsWith("数据截至")) {
        badge->setStyleSheet(
            "background:#fee2e2; color:#991b1b; border-radius:10px; "
            "font-size:11px; font-weight:600; padding:2px 8px;");
    } else {
        badge->setStyleSheet(
            "background:#f3f4f6; color:#6b7280; border-radius:10px; "
            "font-size:11px; font-weight:500; padding:2px 8px;");
    }
    topRow->addWidget(badge);
    layout->addLayout(topRow);

    // 指标编码
    auto* codeLabel = new QLabel(QString("编码: %1").arg(code), card);
    codeLabel->setObjectName("cardLabel");
    codeLabel->setWordWrap(true);
    layout->addWidget(codeLabel);

    // 来源说明
    if (!sourceDesc.isEmpty()) {
        auto* srcLabel = new QLabel(sourceDesc, card);
        srcLabel->setObjectName("cardLabel");
        srcLabel->setWordWrap(true);
        srcLabel->setMaximumHeight(32);
        layout->addWidget(srcLabel);
    }

    // 底部元信息行
    auto* metaRow = new QHBoxLayout();
    metaRow->setSpacing(16);

    auto* unitLabel = new QLabel(QString("单位: %1").arg(unit.isEmpty() ? "-" : unit), card);
    unitLabel->setObjectName("labelSubtitle");
    metaRow->addWidget(unitLabel);

    auto* countLabel = new QLabel(QString("记录: %1 条").arg(recordCount), card);
    countLabel->setObjectName("labelSubtitle");
    metaRow->addWidget(countLabel);

    metaRow->addStretch();

    if (!latestPeriod.isEmpty()) {
        auto* periodLabel = new QLabel(QString("最新: %1").arg(latestPeriod), card);
        periodLabel->setObjectName("labelSubtitle");
        metaRow->addWidget(periodLabel);
    }

    layout->addLayout(metaRow);

    return card;
}
