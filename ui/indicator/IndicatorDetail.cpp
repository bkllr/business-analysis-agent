#include "IndicatorDetail.h"
#include <QScrollArea>
#include <QJsonArray>
#include <QTableWidgetItem>

IndicatorDetail::IndicatorDetail(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();
}

void IndicatorDetail::setupUi()
{
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(16, 16, 16, 16);
    outerLayout->setSpacing(12);

    // 表单
    auto* formWidget = new QWidget(this);
    m_formLayout = new QFormLayout(formWidget);
    m_formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    m_formLayout->setRowWrapPolicy(QFormLayout::DontWrapRows);
    m_formLayout->setSpacing(10);

    auto makeLineEdit = [&](bool readOnly = true) -> QLineEdit* {
        auto* e = new QLineEdit(formWidget);
        e->setReadOnly(readOnly);
        return e;
    };

    m_nameEdit     = makeLineEdit();
    m_codeEdit     = makeLineEdit();   // 编码不允许修改
    m_unitEdit     = makeLineEdit();
    m_categoryEdit = makeLineEdit();   // 分类不直接编辑

    m_sourceEdit = new QTextEdit(formWidget);
    m_sourceEdit->setReadOnly(true);
    m_sourceEdit->setFixedHeight(60);

    m_calcEdit = new QTextEdit(formWidget);
    m_calcEdit->setReadOnly(true);
    m_calcEdit->setFixedHeight(60);

    m_deptEdit = makeLineEdit();

    m_updateLabel = new QLabel("--", formWidget);
    m_updateLabel->setObjectName("hintText");

    m_formLayout->addRow("指标名称：", m_nameEdit);
    m_formLayout->addRow("指标编码：", m_codeEdit);
    m_formLayout->addRow("单位：",     m_unitEdit);
    m_formLayout->addRow("所属分类：", m_categoryEdit);
    m_formLayout->addRow("来源说明：", m_sourceEdit);
    m_formLayout->addRow("计算公式：", m_calcEdit);
    m_formLayout->addRow("责任部门：", m_deptEdit);
    m_formLayout->addRow("最近更新：", m_updateLabel);

    outerLayout->addWidget(formWidget);

    // 操作按钮
    auto* btnRow = new QWidget(this);
    auto* btnLayout = new QHBoxLayout(btnRow);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(8);

    m_editBtn   = new QPushButton("编辑", btnRow);
    m_saveBtn   = new QPushButton("保存", btnRow);
    m_cancelBtn = new QPushButton("取消", btnRow);

    m_editBtn->setObjectName("btnPrimary");
    m_saveBtn->setObjectName("btnPrimary");
    m_cancelBtn->setObjectName("btnSecondary");

    m_editBtn->setFixedHeight(32);
    m_saveBtn->setFixedHeight(32);
    m_cancelBtn->setFixedHeight(32);

    m_saveBtn->setVisible(false);
    m_cancelBtn->setVisible(false);
    m_editBtn->setVisible(false);  // 默认隐藏，setEditable 控制

    connect(m_editBtn,   &QPushButton::clicked, this, &IndicatorDetail::onEditClicked);
    connect(m_saveBtn,   &QPushButton::clicked, this, &IndicatorDetail::onSaveClicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &IndicatorDetail::onCancelClicked);

    btnLayout->addStretch();
    btnLayout->addWidget(m_editBtn);
    btnLayout->addWidget(m_saveBtn);
    btnLayout->addWidget(m_cancelBtn);
    outerLayout->addWidget(btnRow);

    // P1-4: 血缘与版本标签页
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setFixedHeight(220);

    // ---- 血缘 Tab ----
    auto* lineageTab = new QWidget();
    auto* lineageLayout = new QVBoxLayout(lineageTab);
    lineageLayout->setContentsMargins(8, 8, 8, 8);

    m_lineageHint = new QLabel("请选择一个指标查看血缘关系", lineageTab);
    m_lineageHint->setObjectName("hintText");
    m_lineageHint->setAlignment(Qt::AlignCenter);
    lineageLayout->addWidget(m_lineageHint);

    m_lineageTable = new QTableWidget(lineageTab);
    m_lineageTable->setObjectName("dataTable");
    m_lineageTable->setColumnCount(4);
    m_lineageTable->setHorizontalHeaderLabels({"方向", "指标编码", "关系", "说明"});
    m_lineageTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_lineageTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_lineageTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_lineageTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_lineageTable->verticalHeader()->setVisible(false);
    m_lineageTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_lineageTable->setVisible(false);
    lineageLayout->addWidget(m_lineageTable);

    m_tabWidget->addTab(lineageTab, "血缘关系");

    // ---- 版本 Tab ----
    auto* versionTab = new QWidget();
    auto* versionLayout = new QVBoxLayout(versionTab);
    versionLayout->setContentsMargins(8, 8, 8, 8);

    m_versionHint = new QLabel("请选择一个指标查看版本历史", versionTab);
    m_versionHint->setObjectName("hintText");
    m_versionHint->setAlignment(Qt::AlignCenter);
    versionLayout->addWidget(m_versionHint);

    m_versionTable = new QTableWidget(versionTab);
    m_versionTable->setObjectName("dataTable");
    m_versionTable->setColumnCount(4);
    m_versionTable->setHorizontalHeaderLabels({"版本", "名称", "单位", "变更说明"});
    m_versionTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_versionTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_versionTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_versionTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_versionTable->verticalHeader()->setVisible(false);
    m_versionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_versionTable->setVisible(false);
    versionLayout->addWidget(m_versionTable);

    m_tabWidget->addTab(versionTab, "版本历史");
    outerLayout->addWidget(m_tabWidget);

    // 连接信号
    connect(m_apiClient, &IApiClient::indicatorLineageFinished,
            this, &IndicatorDetail::onLineageLoaded);
    connect(m_apiClient, &IApiClient::indicatorVersionsFinished,
            this, &IndicatorDetail::onVersionsLoaded);

    outerLayout->addStretch();
}

void IndicatorDetail::setIndicator(const IndicatorDef& indicator)
{
    m_current = indicator;
    m_editing = false;

    m_nameEdit->setText(indicator.name);
    m_codeEdit->setText(indicator.code);
    m_unitEdit->setText(indicator.unit);
    m_categoryEdit->setText(indicator.categoryName.isEmpty()
                             ? indicator.categoryCode : indicator.categoryName);
    m_sourceEdit->setPlainText(indicator.sourceDesc);
    m_calcEdit->setPlainText(indicator.calcExpression);
    m_deptEdit->setText(indicator.department);
    m_updateLabel->setText(indicator.lastUpdateTime.isEmpty() ? "--" : indicator.lastUpdateTime);

    // 回到只读
    setReadOnly(true);
    m_saveBtn->setVisible(false);
    m_cancelBtn->setVisible(false);
    m_editBtn->setVisible(m_editable);
}

void IndicatorDetail::setEditable(bool editable)
{
    m_editable = editable;
    m_editBtn->setVisible(editable && !m_editing);
}

void IndicatorDetail::clear()
{
    m_nameEdit->clear();
    m_codeEdit->clear();
    m_unitEdit->clear();
    m_categoryEdit->clear();
    m_sourceEdit->clear();
    m_calcEdit->clear();
    m_deptEdit->clear();
    m_updateLabel->setText("--");
}

void IndicatorDetail::onEditClicked()
{
    m_editing = true;
    setReadOnly(false);
    m_codeEdit->setReadOnly(true);     // 编码不可改
    m_categoryEdit->setReadOnly(true); // 分类不可改

    m_editBtn->setVisible(false);
    m_saveBtn->setVisible(true);
    m_cancelBtn->setVisible(true);
}

void IndicatorDetail::onSaveClicked()
{
    emit saveRequested(gatherFormData());
    m_editing = false;
    setReadOnly(true);
    m_saveBtn->setVisible(false);
    m_cancelBtn->setVisible(false);
    m_editBtn->setVisible(m_editable);
}

void IndicatorDetail::onCancelClicked()
{
    // 还原
    setIndicator(m_current);
}

IndicatorDef IndicatorDetail::gatherFormData() const
{
    IndicatorDef def = m_current;
    def.name           = m_nameEdit->text().trimmed();
    def.unit           = m_unitEdit->text().trimmed();
    def.sourceDesc     = m_sourceEdit->toPlainText().trimmed();
    def.calcExpression = m_calcEdit->toPlainText().trimmed();
    def.department     = m_deptEdit->text().trimmed();
    return def;
}

void IndicatorDetail::setReadOnly(bool ro)
{
    m_nameEdit->setReadOnly(ro);
    m_unitEdit->setReadOnly(ro);
    m_sourceEdit->setReadOnly(ro);
    m_calcEdit->setReadOnly(ro);
    m_deptEdit->setReadOnly(ro);
}


// ============================================================
// P1-4: 指标血缘与版本
// ============================================================
void IndicatorDetail::loadLineage(const QString& code)
{
    m_lineageHint->setText("加载中...");
    m_lineageHint->setVisible(true);
    m_lineageTable->setVisible(false);
    m_apiClient->getIndicatorLineage(code);
}

void IndicatorDetail::loadVersions(const QString& code)
{
    m_versionHint->setText("加载中...");
    m_versionHint->setVisible(true);
    m_versionTable->setVisible(false);
    m_apiClient->getIndicatorVersions(code);
}

void IndicatorDetail::onLineageLoaded(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        m_lineageHint->setText("加载失败");
        return;
    }

    QJsonObject data = response.data;
    QJsonArray upstream = data["upstream"].toArray();
    QJsonArray downstream = data["downstream"].toArray();

    int total = upstream.size() + downstream.size();
    if (total == 0) {
        m_lineageHint->setText("无血缘关系");
        return;
    }

    m_lineageHint->setVisible(false);
    m_lineageTable->setVisible(true);
    m_lineageTable->setRowCount(total);

    int row = 0;
    auto fillRow = [&](const QJsonArray& arr, const QString& direction) {
        for (const auto& v : arr) {
            QJsonObject obj = v.toObject();
            auto* dirItem = new QTableWidgetItem(direction);
            if (direction == "上游")
                dirItem->setForeground(QColor("#3b82f6"));
            else
                dirItem->setForeground(QColor("#10B981"));
            m_lineageTable->setItem(row, 0, dirItem);
            m_lineageTable->setItem(row, 1, new QTableWidgetItem(obj["code"].toString()));
            m_lineageTable->setItem(row, 2, new QTableWidgetItem(obj["relation_type"].toString()));
            m_lineageTable->setItem(row, 3, new QTableWidgetItem(obj["description"].toString()));
            ++row;
        }
    };
    fillRow(upstream, "上游");
    fillRow(downstream, "下游");
}

void IndicatorDetail::onVersionsLoaded(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        m_versionHint->setText("加载失败");
        return;
    }

    QJsonArray items = response.data["items"].toArray();
    // Also handle single item vs items
    if (items.isEmpty()) {
        // Try response.data itself as single item
        if (response.data.contains("version")) {
            items = QJsonArray{response.data};
        }
    }
    if (items.isEmpty()) {
        m_versionHint->setText("无版本记录");
        return;
    }

    m_versionHint->setVisible(false);
    m_versionTable->setVisible(true);
    m_versionTable->setRowCount(items.size());

    for (int i = 0; i < items.size(); ++i) {
        QJsonObject v = items[i].toObject();
        m_versionTable->setItem(i, 0, new QTableWidgetItem(
            QString("v%1").arg(v["version"].toInt())));
        m_versionTable->setItem(i, 1, new QTableWidgetItem(v["name"].toString()));
        m_versionTable->setItem(i, 2, new QTableWidgetItem(v["unit"].toString()));
        m_versionTable->setItem(i, 3, new QTableWidgetItem(v["change_reason"].toString()));
    }
}
