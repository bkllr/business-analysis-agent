#include "AuditLogWidget.h"
#include <QHeaderView>
#include <QJsonArray>
#include <QDate>

// ============================================================
// AuditLogWidget 实现
// ============================================================
AuditLogWidget::AuditLogWidget(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();
    connect(m_apiClient, &IApiClient::auditLogsFinished,
            this, &AuditLogWidget::onAuditLogsFinished);
}

void AuditLogWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 8, 0, 0);
    layout->setSpacing(8);

    // 筛选行
    auto* filterRow = new QWidget(this);
    auto* filterLayout = new QHBoxLayout(filterRow);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(8);

    filterLayout->addWidget(new QLabel("开始日期：", filterRow));
    m_startDate = new QDateEdit(filterRow);
    m_startDate->setCalendarPopup(true);
    m_startDate->setDate(QDate::currentDate().addDays(-30));
    m_startDate->setFixedHeight(32);
    filterLayout->addWidget(m_startDate);

    filterLayout->addWidget(new QLabel("结束日期：", filterRow));
    m_endDate = new QDateEdit(filterRow);
    m_endDate->setCalendarPopup(true);
    m_endDate->setDate(QDate::currentDate());
    m_endDate->setFixedHeight(32);
    filterLayout->addWidget(m_endDate);

    filterLayout->addWidget(new QLabel("用户：", filterRow));
    m_userFilter = new QComboBox(filterRow);
    m_userFilter->setFixedHeight(32);
    m_userFilter->setFixedWidth(130);
    m_userFilter->addItem("全部用户", "");
    filterLayout->addWidget(m_userFilter);

    auto* queryBtn = new QPushButton("查询", filterRow);
    queryBtn->setObjectName("btnPrimary");
    queryBtn->setFixedHeight(32);
    connect(queryBtn, &QPushButton::clicked, this, &AuditLogWidget::onQueryClicked);
    filterLayout->addWidget(queryBtn);

    filterLayout->addStretch();

    m_countLabel = new QLabel("", filterRow);
    m_countLabel->setObjectName("hintText");
    filterLayout->addWidget(m_countLabel);

    layout->addWidget(filterRow);

    // 日志表格
    m_table = new QTableWidget(this);
    m_table->setObjectName("dataTable");
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({"ID", "用户", "操作", "对象", "详情", "IP地址", "时间"});
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 50);
    m_table->setColumnWidth(1, 100);
    m_table->setColumnWidth(2, 100);
    m_table->setColumnWidth(3, 140);
    m_table->setColumnWidth(5, 110);
    m_table->setColumnWidth(6, 160);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    layout->addWidget(m_table);
}

void AuditLogWidget::loadLogs()
{
    onQueryClicked();
}

void AuditLogWidget::onQueryClicked()
{
    const QString start = m_startDate->date().toString("yyyy-MM-dd");
    const QString end   = m_endDate->date().toString("yyyy-MM-dd");
    const QString userId = m_userFilter->currentData().toString();
    m_apiClient->getAuditLogs(start, end, 100, userId);
    m_countLabel->setText("加载中...");
}

void AuditLogWidget::onAuditLogsFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        m_countLabel->setText("加载失败");
        return;
    }

    QList<AuditLog> logs;
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        logs << AuditLog::fromJson(v.toObject());
    }

    // 填充用户过滤下拉框（从结果中提取唯一用户）
    if (m_userFilter->count() <= 1) {
        QSet<QString> seen;
        for (const auto& log : logs) {
            if (!log.username.isEmpty() && !seen.contains(log.username)) {
                seen.insert(log.username);
                m_userFilter->addItem(log.username, QString::number(log.userId));
            }
        }
    }

    populateTable(logs);
    m_countLabel->setText(QString("共 %1 条记录").arg(logs.size()));
}

void AuditLogWidget::populateTable(const QList<AuditLog>& logs)
{
    m_table->setRowCount(logs.size());
    for (int row = 0; row < logs.size(); ++row) {
        const auto& log = logs.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(log.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(log.username));
        m_table->setItem(row, 2, new QTableWidgetItem(log.action));
        m_table->setItem(row, 3, new QTableWidgetItem(log.target));
        m_table->setItem(row, 4, new QTableWidgetItem(log.detail));
        m_table->setItem(row, 5, new QTableWidgetItem(log.ipAddr));
        m_table->setItem(row, 6, new QTableWidgetItem(log.timestamp));
    }
}

// ============================================================
// TaskMonitorWidget 实现
// ============================================================
TaskMonitorWidget::TaskMonitorWidget(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();
    connect(m_apiClient, &IApiClient::taskStatusFinished,
            this, &TaskMonitorWidget::onTaskStatusFinished);

    // 定时自动刷新（30秒）
    m_timer = new QTimer(this);
    m_timer->setInterval(30000);
    connect(m_timer, &QTimer::timeout, this, &TaskMonitorWidget::loadStatus);
    m_timer->start();
}

void TaskMonitorWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 8, 0, 0);
    layout->setSpacing(8);

    auto* headerRow = new QWidget(this);
    auto* hl = new QHBoxLayout(headerRow);
    hl->setContentsMargins(0, 0, 0, 0);

    auto* titleLbl = new QLabel("系统任务状态", headerRow);
    titleLbl->setObjectName("sectionTitle");
    hl->addWidget(titleLbl);
    hl->addStretch();

    auto* refreshBtn = new QPushButton("刷新", headerRow);
    refreshBtn->setObjectName("btnSecondary");
    refreshBtn->setFixedHeight(30);
    connect(refreshBtn, &QPushButton::clicked, this, &TaskMonitorWidget::loadStatus);
    hl->addWidget(refreshBtn);
    layout->addWidget(headerRow);

    m_statusLabel = new QLabel("", this);
    m_statusLabel->setObjectName("hintText");
    layout->addWidget(m_statusLabel);

    m_table = new QTableWidget(this);
    m_table->setObjectName("dataTable");
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({"任务名称", "状态", "最近执行时间", "说明"});
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 160);
    m_table->setColumnWidth(1, 80);
    m_table->setColumnWidth(2, 160);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    layout->addWidget(m_table);
}

void TaskMonitorWidget::loadStatus()
{
    m_apiClient->getTaskStatus();
    m_statusLabel->setText("刷新中...");
}

void TaskMonitorWidget::onTaskStatusFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) {
        m_statusLabel->setText("加载失败");
        return;
    }

    const auto arr = response.data["tasks"].toArray();
    m_table->setRowCount(arr.size());

    for (int row = 0; row < arr.size(); ++row) {
        const auto obj = arr.at(row).toObject();
        m_table->setItem(row, 0, new QTableWidgetItem(obj["name"].toString()));

        const QString status = obj["status"].toString();
        QString statusDisplay;
        if (status == "running")      statusDisplay = "运行中";
        else if (status == "success") statusDisplay = "正常";
        else if (status == "failed")  statusDisplay = "异常";
        else                          statusDisplay = status;

        auto* statusItem = new QTableWidgetItem(statusDisplay);
        if (status == "running") {
            statusItem->setForeground(QColor("#F59E0B"));
        } else if (status == "success") {
            statusItem->setForeground(QColor("#10B981"));
        } else if (status == "failed") {
            statusItem->setForeground(QColor("#EF4444"));
        }
        m_table->setItem(row, 1, statusItem);
        m_table->setItem(row, 2, new QTableWidgetItem(obj["last_run"].toString()));
        m_table->setItem(row, 3, new QTableWidgetItem(obj["description"].toString()));
    }
    m_statusLabel->setText(QString("已刷新 | 共 %1 项任务 | 每30秒自动刷新").arg(arr.size()));
}
