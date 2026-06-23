#include "IndicatorDetail.h"
#include <QScrollArea>

IndicatorDetail::IndicatorDetail(QWidget* parent)
    : QWidget(parent)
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
