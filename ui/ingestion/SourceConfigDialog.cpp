#include "SourceConfigDialog.h"

SourceConfigDialog::SourceConfigDialog(IApiClient* apiClient, QWidget* parent)
    : QDialog(parent)
    , m_apiClient(apiClient)
{
    setupUi();
    connect(m_apiClient, &IApiClient::testIngestionSourceFinished,
            this, &SourceConfigDialog::onTestFinished);
}

void SourceConfigDialog::setupUi()
{
    setWindowTitle("数据源配置");
    setMinimumWidth(480);
    setModal(true);

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setSpacing(16);
    outerLayout->setContentsMargins(24, 20, 24, 20);

    auto* form = new QWidget(this);
    auto* formLayout = new QFormLayout(form);
    formLayout->setSpacing(10);
    formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_nameEdit = new QLineEdit(form);
    m_nameEdit->setPlaceholderText("数据源名称");
    formLayout->addRow("名称：", m_nameEdit);

    m_typeCombo = new QComboBox(form);
    m_typeCombo->addItem("MySQL",      "mysql");
    m_typeCombo->addItem("Oracle",     "oracle");
    m_typeCombo->addItem("PostgreSQL", "postgresql");
    m_typeCombo->addItem("REST API",   "rest");
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SourceConfigDialog::onDbTypeChanged);
    formLayout->addRow("类型：", m_typeCombo);

    m_hostEdit = new QLineEdit(form);
    m_hostEdit->setPlaceholderText("hostname 或 IP");
    formLayout->addRow("主机：", m_hostEdit);

    m_portEdit = new QLineEdit(form);
    m_portEdit->setPlaceholderText("端口（默认3306）");
    formLayout->addRow("端口：", m_portEdit);

    m_dbNameEdit = new QLineEdit(form);
    m_dbNameEdit->setPlaceholderText("数据库名");
    formLayout->addRow("数据库：", m_dbNameEdit);

    m_userEdit = new QLineEdit(form);
    m_userEdit->setPlaceholderText("用户名");
    formLayout->addRow("用户名：", m_userEdit);

    m_passEdit = new QLineEdit(form);
    m_passEdit->setEchoMode(QLineEdit::Password);
    m_passEdit->setPlaceholderText("密码（留空表示不修改）");
    formLayout->addRow("密码：", m_passEdit);

    m_apiUrlLabel = new QLabel("API URL：", form);
    m_apiUrlEdit = new QLineEdit(form);
    m_apiUrlEdit->setPlaceholderText("REST API 地址");
    formLayout->addRow(m_apiUrlLabel, m_apiUrlEdit);

    outerLayout->addWidget(form);

    // 测试结果
    m_testResult = new QLabel("", this);
    m_testResult->setObjectName("hintText");
    outerLayout->addWidget(m_testResult);

    // 按钮行
    auto* btnRow = new QWidget(this);
    auto* btnLayout = new QHBoxLayout(btnRow);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(8);

    m_testBtn = new QPushButton("测试连接", btnRow);
    m_testBtn->setObjectName("btnSecondary");
    m_testBtn->setFixedHeight(34);

    m_saveBtn = new QPushButton("保存", btnRow);
    m_saveBtn->setObjectName("btnPrimary");
    m_saveBtn->setFixedHeight(34);

    auto* cancelBtn = new QPushButton("取消", btnRow);
    cancelBtn->setObjectName("btnSecondary");
    cancelBtn->setFixedHeight(34);

    connect(m_testBtn,  &QPushButton::clicked, this, &SourceConfigDialog::onTestClicked);
    connect(m_saveBtn,  &QPushButton::clicked, this, &SourceConfigDialog::onSaveClicked);
    connect(cancelBtn,  &QPushButton::clicked, this, &QDialog::reject);

    btnLayout->addWidget(m_testBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(m_saveBtn);
    outerLayout->addWidget(btnRow);

    // 初始状态：REST字段隐藏
    onDbTypeChanged(0);
}

void SourceConfigDialog::setSource(const IngestionSource& source)
{
    m_source = source;
    m_isEdit = true;

    m_nameEdit->setText(source.name);

    // 设置 DbType
    using DbType = Constants::DbType;
    int idx = 0;
    if (source.dbType == DbType::Oracle)     idx = 1;
    else if (source.dbType == DbType::PostgreSQL) idx = 2;
    else if (source.dbType == DbType::REST)  idx = 3;
    m_typeCombo->setCurrentIndex(idx);

    m_hostEdit->setText(source.host);
    m_portEdit->setText(source.port > 0 ? QString::number(source.port) : "");
    m_dbNameEdit->setText(source.dbName);
    m_userEdit->setText(source.username);
    m_apiUrlEdit->setText(source.apiUrl);
}

IngestionSource SourceConfigDialog::getSource() const
{
    IngestionSource src = m_source;
    src.name    = m_nameEdit->text().trimmed();
    src.host    = m_hostEdit->text().trimmed();
    src.port    = m_portEdit->text().toInt();
    src.dbName  = m_dbNameEdit->text().trimmed();
    src.username = m_userEdit->text().trimmed();
    src.apiUrl  = m_apiUrlEdit->text().trimmed();

    using DbType = Constants::DbType;
    switch (m_typeCombo->currentIndex()) {
    case 0: src.dbType = DbType::MySQL;      break;
    case 1: src.dbType = DbType::Oracle;     break;
    case 2: src.dbType = DbType::PostgreSQL; break;
    case 3: src.dbType = DbType::REST;       break;
    default: break;
    }
    return src;
}

void SourceConfigDialog::onDbTypeChanged(int index)
{
    bool isRest = (index == 3);
    m_hostEdit->setVisible(!isRest);
    m_portEdit->setVisible(!isRest);
    m_dbNameEdit->setVisible(!isRest);
    m_userEdit->setVisible(!isRest);
    m_passEdit->setVisible(!isRest);
    m_apiUrlEdit->setVisible(isRest);
    m_apiUrlLabel->setVisible(isRest);
}

void SourceConfigDialog::onTestClicked()
{
    if (m_source.id > 0) {
        m_testResult->setText("测试中...");
        m_testBtn->setEnabled(false);
        m_apiClient->testIngestionSource(m_source.id);
    } else {
        m_testResult->setText("请先保存数据源后再测试连接");
    }
}

void SourceConfigDialog::onTestFinished(const ApiResponse& response)
{
    m_testBtn->setEnabled(true);
    if (response.isSuccess()) {
        m_testResult->setStyleSheet("color:#10B981;");
        m_testResult->setText("✓ 连接测试成功");
    } else {
        m_testResult->setStyleSheet("color:#EF4444;");
        m_testResult->setText("✗ 连接失败：" + response.message);
    }
}

void SourceConfigDialog::onSaveClicked()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        m_testResult->setStyleSheet("color:#EF4444;");
        m_testResult->setText("请填写数据源名称");
        return;
    }
    accept();
}
