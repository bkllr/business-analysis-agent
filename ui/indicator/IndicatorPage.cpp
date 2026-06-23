#include "IndicatorPage.h"
#include "IndicatorTree.h"
#include "IndicatorDetail.h"
#include <QJsonArray>
#include <QFrame>
#include <QMessageBox>
#include <QShowEvent>

IndicatorPage::IndicatorPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();

    connect(m_apiClient, &IApiClient::indicatorsFinished,
            this, &IndicatorPage::onIndicatorsFinished);
    connect(m_apiClient, &IApiClient::indicatorCategoriesFinished,
            this, &IndicatorPage::onCategoriesFinished);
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

    // ---- 分割区 ----
    auto* splitter = new QSplitter(Qt::Horizontal, this);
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
    m_detail = new IndicatorDetail(splitter);
    splitter->addWidget(m_detail);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter, 1);

    // 连接树和详情
    connect(m_tree, &IndicatorTree::indicatorSelected,
            this, &IndicatorPage::onIndicatorSelected);
    connect(m_detail, &IndicatorDetail::saveRequested,
            this, &IndicatorPage::onSaveRequested);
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
