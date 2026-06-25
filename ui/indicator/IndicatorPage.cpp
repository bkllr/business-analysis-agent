#include "IndicatorPage.h"
#include "IndicatorTree.h"
#include "IndicatorDetail.h"
#include "AssetCatalogWidget.h"
#include <QJsonArray>
#include <QFrame>
#include <QMessageBox>
#include <QShowEvent>
#include <QTimer>

IndicatorPage::IndicatorPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();

    connect(m_apiClient, &IApiClient::indicatorsFinished,
            this, &IndicatorPage::onIndicatorsFinished);
    connect(m_apiClient, &IApiClient::indicatorCategoriesFinished,
            this, &IndicatorPage::onCategoriesFinished);
    connect(m_apiClient, &IApiClient::indicatorCatalogFinished,
            this, &IndicatorPage::onCatalogFinished);
    connect(m_apiClient, &IApiClient::updateIndicatorFinished,
            this, &IndicatorPage::onUpdateIndicatorFinished);
}

void IndicatorPage::setupUi()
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
    tl->setSpacing(12);

    auto* titleLabel = new QLabel("📋 指标管理", titleBar);
    titleLabel->setObjectName("pageTitle");
    tl->addWidget(titleLabel);
    tl->addStretch();

    m_searchEdit = new QLineEdit(titleBar);
    m_searchEdit->setPlaceholderText("搜索指标名称...");
    m_searchEdit->setFixedWidth(200);
    m_searchEdit->setFixedHeight(32);
    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &IndicatorPage::onSearchTextChanged);
    tl->addWidget(m_searchEdit);

    m_statusLabel = new QLabel("", titleBar);
    m_statusLabel->setObjectName("hintText");
    tl->addWidget(m_statusLabel);

    mainLayout->addWidget(titleBar);

    // ---- 标签页 ----
    m_tabWidget = new QTabWidget(this);
    mainLayout->addWidget(m_tabWidget, 1);

    // ============================================================
    // 标签页1: 指标管理（原有功能）
    // ============================================================
    m_mgmtTab = new QWidget();
    auto* mgmtLayout = new QVBoxLayout(m_mgmtTab);
    mgmtLayout->setContentsMargins(0, 0, 0, 0);

    auto* splitter = new QSplitter(Qt::Horizontal, m_mgmtTab);
    splitter->setChildrenCollapsible(false);

    // 左侧树
    auto* treeWrapper = new QWidget(splitter);
    treeWrapper->setMinimumWidth(220);
    treeWrapper->setMaximumWidth(320);
    auto* treeLayout = new QVBoxLayout(treeWrapper);
    treeLayout->setContentsMargins(0, 0, 0, 0);
    m_tree = new IndicatorTree(treeWrapper);
    treeLayout->addWidget(m_tree);
    splitter->addWidget(treeWrapper);

    // 右侧详情
    m_detail = new IndicatorDetail(m_apiClient, splitter);
    splitter->addWidget(m_detail);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    mgmtLayout->addWidget(splitter);
    m_tabWidget->addTab(m_mgmtTab, "指标管理");

    // 连接树和详情
    connect(m_tree, &IndicatorTree::indicatorSelected,
            this, &IndicatorPage::onIndicatorSelected);
    connect(m_detail, &IndicatorDetail::saveRequested,
            this, &IndicatorPage::onSaveRequested);

    // ============================================================
    // 标签页2: 数据资产目录（IM-05）
    // ============================================================
    m_catalogWidget = new AssetCatalogWidget();
    m_tabWidget->addTab(m_catalogWidget, "数据资产目录");
}

void IndicatorPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        loadData();
    }
}

void IndicatorPage::loadData()
{
    m_statusLabel->setText("加载中...");
    m_apiClient->getIndicatorCategories();
    m_apiClient->getIndicators();
    m_apiClient->getIndicatorCatalog();
}

void IndicatorPage::setCurrentUser(const UserModel& user)
{
    m_currentUser = user;
    m_detail->setEditable(user.canManageIndicators());
}

void IndicatorPage::onIndicatorsFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        m_statusLabel->setText("加载失败");
        return;
    }

    m_allIndicators.clear();
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        m_allIndicators << IndicatorDef::fromJson(v.toObject());
    }

    m_tree->setIndicators(m_allIndicators);
    m_statusLabel->setText(QString("共 %1 个指标").arg(m_allIndicators.size()));
}

void IndicatorPage::onCategoriesFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) return;

    m_categories.clear();
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        m_categories << IndicatorCategory::fromJson(v.toObject());
    }

    m_tree->setCategories(m_categories);
}

void IndicatorPage::onIndicatorSelected(const IndicatorDef& indicator)
{
    m_detail->setIndicator(indicator);
    m_detail->setEditable(m_currentUser.canManageIndicators());
    // P1-4: 加载血缘和版本
    m_detail->loadLineage(indicator.code);
    m_detail->loadVersions(indicator.code);
}

void IndicatorPage::onSaveRequested(const IndicatorDef& indicator)
{
    m_apiClient->updateIndicator(indicator.code, indicator.toJson());
    m_statusLabel->setText("保存中...");
}

void IndicatorPage::onUpdateIndicatorFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setText("保存成功");
    } else {
        m_statusLabel->setText("保存失败：" + response.message);
    }
}

void IndicatorPage::onSearchTextChanged(const QString& text)
{
    if (text.trimmed().isEmpty()) {
        m_tree->setIndicators(m_allIndicators);
        return;
    }

    QList<IndicatorDef> filtered;
    for (const auto& ind : m_allIndicators) {
        if (ind.name.contains(text, Qt::CaseInsensitive)
            || ind.code.contains(text, Qt::CaseInsensitive)) {
            filtered << ind;
        }
    }
    m_tree->setIndicators(filtered);
}

void IndicatorPage::onCatalogSearchTextChanged(const QString& text)
{
    if (text.trimmed().isEmpty()) {
        loadCatalog();
        return;
    }
    // 延迟300ms防抖搜索
    QTimer::singleShot(300, this, [this, text]() {
        if (m_catalogSearchEdit && m_catalogSearchEdit->text() == text) {
            m_apiClient->getIndicatorCatalog(text);
        }
    });
}

// ============================================================
// IM-05: 数据资产目录
// ============================================================
void IndicatorPage::loadCatalog()
{
    m_apiClient->getIndicatorCatalog();
}

void IndicatorPage::onCatalogFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        return;
    }
    // 直接渲染到目录组件，无论当前是否可见
    m_catalogWidget->loadCatalog(response.data);
    // 确保组件在布局后可见
    m_catalogWidget->updateGeometry();
}
