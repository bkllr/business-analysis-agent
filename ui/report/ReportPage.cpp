#include "ReportPage.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QJsonArray>
#include <QFileDialog>
#include <QStandardPaths>
#include <QFrame>
#include <QMessageBox>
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
}

void ReportPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        loadMonths();
        loadTasks();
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
