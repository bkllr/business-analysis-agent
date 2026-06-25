#include "ReportPage.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QJsonArray>
#include <QFileDialog>
#include <QStandardPaths>
#include <QFrame>
#include <QMessageBox>
#include <QCheckBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QTimer>
#include <QShowEvent>
#include <QHBoxLayout>

ReportPage::ReportPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();

    connect(m_apiClient, &IApiClient::reportGenerateFinished,
            this, &ReportPage::onReportGenerateFinished);
    connect(m_apiClient, &IApiClient::reportTasksFinished,
            this, &ReportPage::onReportTasksFinished);
    connect(m_apiClient, &IApiClient::downloadReportFinished,
            this, &ReportPage::onDownloadFinished);
        connect(m_apiClient, &IApiClient::availableMonthsFinished,
            this, &ReportPage::onAvailableMonthsFinished);

    // P1-3: 模板管理信号
    connect(m_apiClient, &IApiClient::reportTemplatesFinished,
            this, &ReportPage::onTemplatesLoaded);
    connect(m_apiClient, &IApiClient::reportTemplateActionFinished,
            this, &ReportPage::onTemplateActionFinished);
    connect(m_apiClient, &IApiClient::generateFromTemplateFinished,
            this, &ReportPage::onTemplateGenerateFinished);
}

void ReportPage::setupUi()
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
    auto* titleLabel = new QLabel("📄 报告生成", titleBar);
    titleLabel->setObjectName("pageTitle");
    tl->addWidget(titleLabel);
    tl->addStretch();
    mainLayout->addWidget(titleBar);

    // ---- 操作区 ----
    auto* opArea = new QWidget(this);
    opArea->setObjectName("sectionCard");
    auto* opLayout = new QHBoxLayout(opArea);
    opLayout->setContentsMargins(24, 16, 24, 16);
    opLayout->setSpacing(16);

    opLayout->addWidget(new QLabel("月份：", opArea));
    m_monthCombo = new QComboBox(opArea);
    m_monthCombo->setFixedWidth(130);
    m_monthCombo->addItem("加载中...");
    opLayout->addWidget(m_monthCombo);

    opLayout->addWidget(new QLabel("类型：", opArea));
    m_typeCombo = new QComboBox(opArea);
    m_typeCombo->setFixedWidth(100);
    m_typeCombo->addItem("Word", "word");
    m_typeCombo->addItem("PDF",  "pdf");
    opLayout->addWidget(m_typeCombo);

    m_generateBtn = new QPushButton("一键生成", opArea);
    m_generateBtn->setObjectName("btnPrimary");
    m_generateBtn->setFixedSize(96, 32);
    connect(m_generateBtn, &QPushButton::clicked, this, &ReportPage::onGenerateClicked);
    opLayout->addWidget(m_generateBtn);

    m_statusLabel = new QLabel("", opArea);
    m_statusLabel->setObjectName("hintText");
    opLayout->addWidget(m_statusLabel);

    opLayout->addStretch();

    m_refreshBtn = new QPushButton("刷新列表", opArea);
    m_refreshBtn->setObjectName("btnSecondary");
    m_refreshBtn->setFixedHeight(30);
    m_refreshBtn->setMinimumWidth(88);
    connect(m_refreshBtn, &QPushButton::clicked, this, &ReportPage::onRefreshClicked);
    opLayout->addWidget(m_refreshBtn);

    mainLayout->addWidget(opArea);

    // 分割线
    auto* line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setObjectName("separator");
    mainLayout->addWidget(line);

    // ---- 历史报告表格 ----
    auto* tableArea = new QWidget(this);
    auto* tableLayout = new QVBoxLayout(tableArea);
    tableLayout->setContentsMargins(24, 12, 24, 12);

    auto* tableTitle = new QLabel("历史报告", tableArea);
    tableTitle->setObjectName("sectionTitle");
    tableLayout->addWidget(tableTitle);

    m_taskTable = new QTableWidget(tableArea);
    m_taskTable->setObjectName("dataTable");
    m_taskTable->setColumnCount(7);
    m_taskTable->setHorizontalHeaderLabels({"ID", "报告名称", "类型", "状态", "创建时间", "完成时间", "操作"});
    m_taskTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_taskTable->setColumnWidth(0, 50);
    m_taskTable->setColumnWidth(2, 60);
    m_taskTable->setColumnWidth(3, 70);
    m_taskTable->setColumnWidth(4, 150);
    m_taskTable->setColumnWidth(5, 150);
    m_taskTable->setColumnWidth(6, 80);
    m_taskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_taskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_taskTable->setAlternatingRowColors(true);
    m_taskTable->verticalHeader()->setDefaultSectionSize(36);
    m_taskTable->verticalHeader()->setVisible(false);
    tableLayout->addWidget(m_taskTable);

    mainLayout->addWidget(tableArea, 1);

    // ---- 报告模板管理 ----
    auto* tplArea = new QWidget(this);
    auto* tplLayout = new QVBoxLayout(tplArea);
    tplLayout->setContentsMargins(24, 12, 24, 12);

    auto* tplHeader = new QHBoxLayout();
    auto* tplTitle = new QLabel("报告模板", tplArea);
    tplTitle->setObjectName("sectionTitle");
    tplHeader->addWidget(tplTitle);
    tplHeader->addStretch();
    m_addTemplateBtn = new QPushButton("+ 新建模板", tplArea);
    m_addTemplateBtn->setObjectName("btnPrimary");
    m_addTemplateBtn->setFixedHeight(28);
    connect(m_addTemplateBtn, &QPushButton::clicked, this, &ReportPage::onAddTemplateClicked);
    tplHeader->addWidget(m_addTemplateBtn);
    tplLayout->addLayout(tplHeader);

    // 模板编辑表单（初始隐藏）
    m_templateForm = new QWidget(tplArea);
    m_templateForm->setObjectName("sectionCard");
    m_templateForm->setVisible(false);
    auto* formLayout = new QGridLayout(m_templateForm);
    formLayout->setContentsMargins(12, 8, 12, 8);
    formLayout->setSpacing(6);

    m_tplFormTitle = new QLabel("新建模板", m_templateForm);
    m_tplFormTitle->setObjectName("subTitle");
    formLayout->addWidget(m_tplFormTitle, 0, 0, 1, 3);

    formLayout->addWidget(new QLabel("名称：", m_templateForm), 1, 0);
    m_tplNameEdit = new QLineEdit(m_templateForm);
    m_tplNameEdit->setPlaceholderText("模板名称");
    formLayout->addWidget(m_tplNameEdit, 1, 1);

    formLayout->addWidget(new QLabel("类型：", m_templateForm), 1, 2);
    m_tplTypeCombo = new QComboBox(m_templateForm);
    m_tplTypeCombo->addItem("Word", "word");
    m_tplTypeCombo->addItem("PDF", "pdf");
    formLayout->addWidget(m_tplTypeCombo, 1, 3);

    formLayout->addWidget(new QLabel("定时：", m_templateForm), 2, 0);
    m_tplScheduleChk = new QCheckBox("启用定时推送", m_templateForm);
    formLayout->addWidget(m_tplScheduleChk, 2, 1);

    m_tplCronEdit = new QLineEdit(m_templateForm);
    m_tplCronEdit->setPlaceholderText("cron 表达式，如 0 8 * * * (每日8点)");
    m_tplCronEdit->setEnabled(false);
    formLayout->addWidget(m_tplCronEdit, 2, 2, 1, 2);

    connect(m_tplScheduleChk, &QCheckBox::toggled, m_tplCronEdit, &QLineEdit::setEnabled);

    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    m_templateSaveBtn = new QPushButton("保存", m_templateForm);
    m_templateSaveBtn->setObjectName("btnPrimary");
    m_templateSaveBtn->setFixedSize(60, 28);
    connect(m_templateSaveBtn, &QPushButton::clicked, this, &ReportPage::onTemplateFormSave);
    btnRow->addWidget(m_templateSaveBtn);

    m_templateCancelBtn = new QPushButton("取消", m_templateForm);
    m_templateCancelBtn->setObjectName("btnSecondary");
    m_templateCancelBtn->setFixedSize(60, 28);
    connect(m_templateCancelBtn, &QPushButton::clicked, this, &ReportPage::onTemplateFormCancel);
    btnRow->addWidget(m_templateCancelBtn);
    formLayout->addLayout(btnRow, 3, 0, 1, 4);
    tplLayout->addWidget(m_templateForm);

    // 模板列表
    m_templateTable = new QTableWidget(tplArea);
    m_templateTable->setObjectName("dataTable");
    m_templateTable->setColumnCount(6);
    m_templateTable->setHorizontalHeaderLabels({"ID", "名称", "类型", "定时", "操作", ""});
    m_templateTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_templateTable->setColumnWidth(0, 40);
    m_templateTable->setColumnWidth(2, 60);
    m_templateTable->setColumnWidth(3, 100);
    m_templateTable->setColumnWidth(4, 180);
    m_templateTable->setColumnWidth(5, 0);
    m_templateTable->verticalHeader()->setDefaultSectionSize(32);
    m_templateTable->verticalHeader()->setVisible(false);
    m_templateTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_templateTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tplLayout->addWidget(m_templateTable);

    mainLayout->addWidget(tplArea);
}

void ReportPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        loadMonths();
        loadTasks();
        loadTemplates();
    }
}

void ReportPage::loadTasks()
{
    m_apiClient->getReportTasks(20);
}

void ReportPage::loadMonths()
{
    m_apiClient->getAvailableMonths();
}

void ReportPage::onGenerateClicked()
{
    if (m_generating) return;

    const QString month = m_monthCombo->currentText();
    const QString type  = m_typeCombo->currentData().toString();

    m_apiClient->generateReport(month, type);
    setGenerating(true);
    m_statusLabel->setText("报告生成中，请稍候...");
}

void ReportPage::onRefreshClicked()
{
    loadTasks();
}

void ReportPage::onDownloadClicked(int taskId, const QString& reportType)
{
    // 根据报告类型确定扩展名和过滤器
    bool isPdf = (reportType == "pdf");
    QString ext = isPdf ? "pdf" : "docx";
    QString filter = isPdf ? "PDF 文件 (*.pdf)" : "Word 文件 (*.docx)";

    // 弹出文件保存对话框
    QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    QString filePath = QFileDialog::getSaveFileName(
        this, "保存报告", defaultDir + "/report." + ext, filter);

    if (filePath.isEmpty()) return;

    m_apiClient->downloadReport(taskId, filePath);
    m_statusLabel->setText("正在下载...");
}

void ReportPage::onReportGenerateFinished(const ApiResponse& response)
{
    setGenerating(false);
    if (response.isSuccess()) {
        m_statusLabel->setText("报告生成成功！");
        // 立即刷新列表
        loadTasks();
    } else {
        m_statusLabel->setText("生成失败：" + response.message);
    }
}

void ReportPage::onReportTasksFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        m_statusLabel->setText("加载失败");
        return;
    }

    QList<ReportTask> tasks;
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        tasks << ReportTask::fromJson(v.toObject());
    }

    populateTable(tasks);
    m_statusLabel->setText("");
}

void ReportPage::onDownloadFinished(bool success, const QString& filePath, const QString& errorMsg)
{
    if (success) {
        m_statusLabel->setText("下载完成：" + filePath);
    } else {
        m_statusLabel->setText("下载失败：" + errorMsg);
    }
}

void ReportPage::loadTemplates()
{
    m_apiClient->getReportTemplates();
}

void ReportPage::onAvailableMonthsFinished(const ApiResponse& response)
{
    m_monthCombo->clear();
    if (response.isSuccess()) {
        const auto arr = response.data["months"].toArray();
        for (const auto& v : arr) {
            m_monthCombo->addItem(v.toString());
        }
    }
    if (m_monthCombo->count() == 0) {
        // 回退：显示默认月份
        m_monthCombo->addItem("无可用月份");
    }
}

void ReportPage::populateTable(const QList<ReportTask>& tasks)
{
    m_taskTable->setRowCount(tasks.size());

    for (int row = 0; row < tasks.size(); ++row) {
        const auto& task = tasks.at(row);

        m_taskTable->setItem(row, 0, new QTableWidgetItem(QString::number(task.id)));
        m_taskTable->setItem(row, 1, new QTableWidgetItem(task.title));
        m_taskTable->setItem(row, 2, new QTableWidgetItem(
            task.reportType == Constants::ReportType::Word ? "Word" : "PDF"));

        // 状态显示中文化
        auto* statusItem = new QTableWidgetItem(task.statusDisplay);
        if (task.status == "success") {
            statusItem->setForeground(QColor("#10B981"));
        } else if (task.status == "failed") {
            statusItem->setForeground(QColor("#EF4444"));
        } else {
            statusItem->setForeground(QColor("#F59E0B"));
        }
        m_taskTable->setItem(row, 3, statusItem);
        m_taskTable->setItem(row, 4, new QTableWidgetItem(task.createTime));
        m_taskTable->setItem(row, 5, new QTableWidgetItem(task.finishTime));

        // 下载按钮 —— 用居中容器包裹，确保对齐
        if (task.status == "success") {
            auto* container = new QWidget(m_taskTable);
            auto* cl = new QHBoxLayout(container);
            cl->setContentsMargins(0, 0, 0, 0);
            cl->setAlignment(Qt::AlignCenter);
            auto* dlBtn = new QPushButton("下载", container);
            dlBtn->setFixedSize(44, 22);
            dlBtn->setCursor(Qt::PointingHandCursor);
            dlBtn->setStyleSheet("QPushButton { background:#3b82f6; color:#fff; border:none; border-radius:3px; font-size:11px; padding:0; min-height:0; max-height:22px; } QPushButton:hover { background:#2563eb; }");
            cl->addWidget(dlBtn);
            const int taskId = task.id;
            const QString taskType = (task.reportType == Constants::ReportType::Word) ? "word" : "pdf";
            connect(dlBtn, &QPushButton::clicked, this, [this, taskId, taskType]() {
                onDownloadClicked(taskId, taskType);
            });
            m_taskTable->setCellWidget(row, 6, container);
        }
    }
}

void ReportPage::setGenerating(bool generating)
{
    m_generating = generating;
    m_generateBtn->setEnabled(!generating);
}


// ============================================================
// P1-3: 报告模板管理
// ============================================================
void ReportPage::onTemplatesLoaded(const ApiResponse& response)
{
    if (!response.isSuccess()) return;

    QJsonArray items = response.data["items"].toArray();
    m_templateTable->setRowCount(items.size());

    for (int i = 0; i < items.size(); ++i) {
        QJsonObject t = items[i].toObject();
        m_templateTable->setItem(i, 0, new QTableWidgetItem(QString::number(t["id"].toInt())));

        // 隐藏列存储编辑所需的数据
        auto* idItem = new QTableWidgetItem(QString::number(t["id"].toInt()));
        m_templateTable->setItem(i, 5, idItem);

        m_templateTable->setItem(i, 1, new QTableWidgetItem(t["name"].toString()));
        m_templateTable->setItem(i, 2, new QTableWidgetItem(
            t["report_type"].toString() == "word" ? "Word" : "PDF"));

        // 定时状态
        bool scheduled = t["schedule_enabled"].toBool();
        QString cronInfo = scheduled ? ("开启 · " + t["schedule_cron"].toString()) : "关闭";
        m_templateTable->setItem(i, 3, new QTableWidgetItem(cronInfo));

        // 操作按钮行
        auto* opWidget = new QWidget(m_templateTable);
        auto* opLayout = new QHBoxLayout(opWidget);
        opLayout->setContentsMargins(2, 0, 2, 0);
        opLayout->setSpacing(4);

        auto* useBtn = new QPushButton("生成", opWidget);
        useBtn->setFixedSize(40, 22);
        useBtn->setStyleSheet("QPushButton{background:#10B981;color:#fff;border:none;border-radius:3px;font-size:11px;padding:0;}QPushButton:hover{background:#059669;}");
        int tplId = t["id"].toInt();
        connect(useBtn, &QPushButton::clicked, this, [this, tplId]() {
            QString month = m_monthCombo->currentText();
            m_apiClient->generateFromTemplate(tplId, month);
            m_statusLabel->setText("基于模板生成中...");
        });
        opLayout->addWidget(useBtn);

        auto* editBtn = new QPushButton("编辑", opWidget);
        editBtn->setFixedSize(40, 22);
        editBtn->setStyleSheet("QPushButton{background:#3b82f6;color:#fff;border:none;border-radius:3px;font-size:11px;padding:0;}QPushButton:hover{background:#2563eb;}");
        QString editName = t["name"].toString();
        QString editType = t["report_type"].toString();
        bool editSched = t["schedule_enabled"].toBool();
        QString editCron = t["schedule_cron"].toString();
        connect(editBtn, &QPushButton::clicked, this, [this, tplId, editName, editType, editSched, editCron]() {
            m_editingTplId = tplId;
            m_tplFormTitle->setText(QString::fromUtf8("\u7f16\u8f91\u6a21\u677f"));
            m_tplNameEdit->setText(editName);
            m_tplTypeCombo->setCurrentIndex(editType == "pdf" ? 1 : 0);
            m_tplScheduleChk->setChecked(editSched);
            if (editSched) m_tplCronEdit->setText(editCron);
            else m_tplCronEdit->clear();
            m_templateForm->setVisible(true);
        });
        opLayout->addWidget(editBtn);

        auto* delBtn = new QPushButton("删除", opWidget);
        delBtn->setFixedSize(40, 22);
        delBtn->setStyleSheet("QPushButton{background:#EF4444;color:#fff;border:none;border-radius:3px;font-size:11px;padding:0;}QPushButton:hover{background:#DC2626;}");
        int delId = tplId;
        connect(delBtn, &QPushButton::clicked, this, [this, delId]() {
            int ret = QMessageBox::question(this, "确认删除", "确定删除该模板？",
                                            QMessageBox::Yes | QMessageBox::No);
            if (ret == QMessageBox::Yes) {
                m_apiClient->deleteReportTemplate(delId);
            }
        });
        opLayout->addWidget(delBtn);
        m_templateTable->setCellWidget(i, 4, opWidget);
    }
}

void ReportPage::onAddTemplateClicked()
{
    m_editingTplId = -1;
    m_tplFormTitle->setText("新建模板");
    m_tplNameEdit->clear();
    m_tplTypeCombo->setCurrentIndex(0);
    m_tplScheduleChk->setChecked(false);
    m_tplCronEdit->clear();
    m_templateForm->setVisible(true);
}

void ReportPage::onEditTemplateClicked()
{
    // Handled inline via button click per row
}

void ReportPage::onDeleteTemplateClicked()
{
    // Handled inline via button click per row
}

void ReportPage::onUseTemplateClicked()
{
    // Handled inline via button click per row
}

void ReportPage::onTemplateFormSave()
{
    QString name = m_tplNameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入模板名称");
        return;
    }

    QJsonObject data;
    data["name"] = name;
    data["report_type"] = m_tplTypeCombo->currentData().toString();
    data["schedule_enabled"] = m_tplScheduleChk->isChecked();
    if (m_tplScheduleChk->isChecked()) {
        data["schedule_cron"] = m_tplCronEdit->text().trimmed();
    }

    if (m_editingTplId > 0) {
        m_apiClient->updateReportTemplate(m_editingTplId, data);
    } else {
        m_apiClient->createReportTemplate(data);
    }
}

void ReportPage::onTemplateFormCancel()
{
    m_templateForm->setVisible(false);
    m_editingTplId = -1;
}

void ReportPage::onTemplateActionFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_templateForm->setVisible(false);
        m_editingTplId = -1;
        loadTemplates();
        m_statusLabel->setText("模板操作成功");
    } else {
        m_statusLabel->setText("操作失败：" + response.message);
    }
}

void ReportPage::onTemplateGenerateFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setText("基于模板的报成已创建");
        loadTasks();
    } else {
        m_statusLabel->setText("生成失败：" + response.message);
    }
}
