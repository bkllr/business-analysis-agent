#include "IngestionPage.h"
#include "SourceConfigDialog.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QJsonArray>
#include <QJsonObject>
#include <QSplitter>
#include <QFrame>
#include <QMessageBox>
#include <QTabWidget>
#include <QTimer>
#include <QShowEvent>
#include <QGroupBox>
#include <QFileDialog>

// ============================================================
// QualityCheckWidget 实现
// ============================================================
QualityCheckWidget::QualityCheckWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_table = new QTableWidget(this);
    m_table->setObjectName("dataTable");
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({"任务ID", "数据源ID", "开始时间", "状态", "记录数", "耗时", "校验报告/错误信息"});
    m_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 60);
    m_table->setColumnWidth(1, 80);
    m_table->setColumnWidth(2, 140);
    m_table->setColumnWidth(3, 70);
    m_table->setColumnWidth(4, 80);
    m_table->setColumnWidth(5, 60);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table);
}

void QualityCheckWidget::setLogs(const QList<IngestionTaskLog>& logs)
{
    m_table->setRowCount(logs.size());
    for (int row = 0; row < logs.size(); ++row) {
        const auto& log = logs.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(log.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(QString::number(log.sourceId)));
        m_table->setItem(row, 2, new QTableWidgetItem(log.startTime));

        // 状态带颜色
        QString statusText = log.status;
        if (statusText == "completed" || statusText == "success") statusText = "✓ 成功";
        else if (statusText == "failed") statusText = "✗ 失败";
        else if (statusText == "running") statusText = "⟳ 运行中";
        auto* statusItem = new QTableWidgetItem(statusText);
        if (log.status == "completed" || log.status == "success") {
            statusItem->setForeground(QColor("#10B981"));
        } else if (log.status == "failed") {
            statusItem->setForeground(QColor("#EF4444"));
        } else if (log.status == "running") {
            statusItem->setForeground(QColor("#3B82F6"));
        }
        m_table->setItem(row, 3, statusItem);

        m_table->setItem(row, 4, new QTableWidgetItem(
            log.recordCount > 0 ? QString::number(log.recordCount) : "--"));

        // 计算耗时
        QString duration = "--";
        if (!log.startTime.isEmpty() && !log.endTime.isEmpty()) {
            // 简化显示
            duration = log.endTime.isEmpty() ? "进行中" : "已完成";
        }
        m_table->setItem(row, 5, new QTableWidgetItem(duration));

        // 校验报告/错误信息
        m_table->setItem(row, 6, new QTableWidgetItem(log.errorMsg));
    }
}

void QualityCheckWidget::clear()
{
    m_table->setRowCount(0);
}

// ============================================================
// IngestionPage 实现
// ============================================================
IngestionPage::IngestionPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();

    connect(m_apiClient, &IApiClient::ingestionSourcesFinished,
            this, &IngestionPage::onIngestionSourcesFinished);
    connect(m_apiClient, &IApiClient::ingestionLogsFinished,
            this, &IngestionPage::onIngestionLogsFinished);
    connect(m_apiClient, &IApiClient::ingestionStatsFinished,
            this, &IngestionPage::onIngestionStatsFinished);
    connect(m_apiClient, &IApiClient::createIngestionSourceFinished,
            this, &IngestionPage::onCreateSourceFinished);
    connect(m_apiClient, &IApiClient::updateIngestionSourceFinished,
            this, &IngestionPage::onUpdateSourceFinished);
    connect(m_apiClient, &IApiClient::deleteIngestionSourceFinished,
            this, &IngestionPage::onDeleteSourceFinished);
    connect(m_apiClient, &IApiClient::testIngestionSourceFinished,
            this, &IngestionPage::onTestSourceFinished);
    connect(m_apiClient, &IApiClient::syncIngestionSourceFinished,
            this, &IngestionPage::onSyncSourceFinished);
    
    // P1-5: CSV 上传
    connect(m_apiClient, &IApiClient::uploadCsvFinished,
            this, &IngestionPage::onUploadCsvFinished);
}

void IngestionPage::setupUi()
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

    auto* titleLabel = new QLabel("🔌 数据接入", titleBar);
    titleLabel->setObjectName("pageTitle");
    tl->addWidget(titleLabel);
    tl->addStretch();

    m_statusLabel = new QLabel("", titleBar);
    m_statusLabel->setObjectName("hintText");
    tl->addWidget(m_statusLabel);

    mainLayout->addWidget(titleBar);

    // ---- 统计卡片行 ----
    auto* statsRow = new QWidget(this);
    auto* statsLayout = new QHBoxLayout(statsRow);
    statsLayout->setContentsMargins(16, 8, 16, 0);
    statsLayout->setSpacing(12);

    auto makeStatCard = [&](const QString& title, const QString& value, const QString& color) {
        auto* card = new QFrame(statsRow);
        card->setObjectName("statCard");
        card->setStyleSheet(QString(
            "QFrame#statCard { background: white; border: 1px solid #E5E7EB; "
            "border-radius: 8px; padding: 12px; }"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(12, 8, 12, 8);
        cl->setSpacing(4);
        auto* titleLbl = new QLabel(title, card);
        titleLbl->setStyleSheet("color: #6B7280; font-size: 12px;");
        auto* valueLbl = new QLabel(value, card);
        valueLbl->setStyleSheet(QString("color: %1; font-size: 24px; font-weight: bold;").arg(color));
        cl->addWidget(titleLbl);
        cl->addWidget(valueLbl);
        return valueLbl;
    };

    m_statSourcesActive = makeStatCard("活跃数据源", "--", "#10B981");
    statsLayout->addWidget(m_statSourcesActive->parentWidget());
    m_statTasksSuccess = makeStatCard("成功任务", "--", "#10B981");
    statsLayout->addWidget(m_statTasksSuccess->parentWidget());
    m_statTasksFailed = makeStatCard("失败任务", "--", "#EF4444");
    statsLayout->addWidget(m_statTasksFailed->parentWidget());
    m_statTotalRecords = makeStatCard("累计记录数", "--", "#3B82F6");
    statsLayout->addWidget(m_statTotalRecords->parentWidget());

    m_refreshStatsBtn = new QPushButton("刷新统计", statsRow);
    m_refreshStatsBtn->setObjectName("btnSecondary");
    m_refreshStatsBtn->setFixedHeight(30);
    statsLayout->addWidget(m_refreshStatsBtn);
    statsLayout->addStretch();

    mainLayout->addWidget(statsRow);

    // ---- 主体区域（上下分割）----
    auto* splitter = new QSplitter(Qt::Vertical, this);

    // 上半：数据源列表 + 操作按钮
    auto* topWidget = new QWidget(splitter);
    auto* topLayout = new QVBoxLayout(topWidget);
    topLayout->setContentsMargins(16, 12, 16, 0);
    topLayout->setSpacing(8);

    // 操作按钮行
    auto* btnRow = new QWidget(topWidget);
    auto* btnLayout = new QHBoxLayout(btnRow);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(8);

    m_addBtn    = new QPushButton("新增数据源", btnRow);
    m_editBtn   = new QPushButton("编辑", btnRow);
    m_deleteBtn = new QPushButton("删除", btnRow);
    m_testBtn   = new QPushButton("测试连接", btnRow);
    m_syncBtn   = new QPushButton("立即同步", btnRow);

    m_addBtn->setObjectName("btnPrimary");
    m_editBtn->setObjectName("btnSecondary");
    m_deleteBtn->setObjectName("btnDanger");
    m_testBtn->setObjectName("btnSecondary");
    m_syncBtn->setObjectName("btnSecondary");

    for (auto* btn : {m_addBtn, m_editBtn, m_deleteBtn, m_testBtn, m_syncBtn}) {
        btn->setFixedHeight(30);
    }

    m_editBtn->setEnabled(false);
    m_deleteBtn->setEnabled(false);
    m_testBtn->setEnabled(false);
    m_syncBtn->setEnabled(false);

    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_editBtn);
    btnLayout->addWidget(m_deleteBtn);
    btnLayout->addWidget(m_testBtn);
    btnLayout->addWidget(m_syncBtn);

    // P1-5: 上传CSV
    m_uploadCsvBtn = new QPushButton("上传CSV", btnRow);
    m_uploadCsvBtn->setObjectName("btnSecondary");
    m_uploadCsvBtn->setFixedHeight(30);
    m_uploadCsvBtn->setEnabled(false);
    connect(m_uploadCsvBtn, &QPushButton::clicked, this, &IngestionPage::onUploadCsvClicked);
    btnLayout->addWidget(m_uploadCsvBtn);

    btnLayout->addStretch();
    topLayout->addWidget(btnRow);

    // 数据源表格
    m_sourceTable = new QTableWidget(topWidget);
    m_sourceTable->setObjectName("dataTable");
    m_sourceTable->setColumnCount(6);
    m_sourceTable->setHorizontalHeaderLabels({"ID", "名称", "类型", "状态", "最近同步", "记录数"});
    m_sourceTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_sourceTable->setColumnWidth(0, 50);
    m_sourceTable->setColumnWidth(2, 80);
    m_sourceTable->setColumnWidth(3, 70);
    m_sourceTable->setColumnWidth(5, 80);
    m_sourceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_sourceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_sourceTable->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(m_sourceTable, &QTableWidget::itemSelectionChanged,
            this, &IngestionPage::onSourceSelectionChanged);
    topLayout->addWidget(m_sourceTable);
    splitter->addWidget(topWidget);

    // 下半：任务日志 Tab
    auto* tabWidget = new QTabWidget(splitter);
    m_qualityWidget = new QualityCheckWidget(tabWidget);
    tabWidget->addTab(m_qualityWidget, "任务日志");
    splitter->addWidget(tabWidget);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    mainLayout->addWidget(splitter, 1);

    connect(m_addBtn,    &QPushButton::clicked, this, &IngestionPage::onAddSourceClicked);
    connect(m_editBtn,   &QPushButton::clicked, this, &IngestionPage::onEditSourceClicked);
    connect(m_deleteBtn, &QPushButton::clicked, this, &IngestionPage::onDeleteSourceClicked);
    connect(m_testBtn,   &QPushButton::clicked, this, &IngestionPage::onTestSourceClicked);
    connect(m_syncBtn,   &QPushButton::clicked, this, &IngestionPage::onSyncSourceClicked);
    connect(m_refreshStatsBtn, &QPushButton::clicked, this, &IngestionPage::onRefreshStatsClicked);
}

void IngestionPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_dataLoaded) {
        m_dataLoaded = true;
        loadSources();
        loadStats();
    }
}

void IngestionPage::loadStats()
{
    m_apiClient->getIngestionStats();
}

void IngestionPage::updateStatsCards(const QJsonObject& stats)
{
    auto sources = stats["sources"].toObject();
    auto tasks = stats["tasks"].toObject();

    m_statSourcesActive->setText(QString::number(sources["active"].toInt()));
    m_statTasksSuccess->setText(QString::number(tasks["success"].toInt()));
    m_statTasksFailed->setText(QString::number(tasks["failed"].toInt()));

    int totalRecords = stats["total_records"].toInt();
    QString recordsStr;
    if (totalRecords >= 1000000) {
        recordsStr = QString::number(totalRecords / 1000000.0, 'f', 1) + "M";
    } else if (totalRecords >= 1000) {
        recordsStr = QString::number(totalRecords / 1000.0, 'f', 1) + "K";
    } else {
        recordsStr = QString::number(totalRecords);
    }
    m_statTotalRecords->setText(recordsStr);
}

void IngestionPage::loadSources()
{
    m_statusLabel->setText("加载中...");
    m_apiClient->getIngestionSources();
}

void IngestionPage::loadLogs(int sourceId)
{
    m_apiClient->getIngestionLogs(sourceId, 30);
}

void IngestionPage::onAddSourceClicked()
{
    auto* dlg = new SourceConfigDialog(m_apiClient, this);
    if (dlg->exec() == QDialog::Accepted) {
        m_apiClient->createIngestionSource(dlg->getSource().toJson());
    }
    dlg->deleteLater();
}

void IngestionPage::onEditSourceClicked()
{
    const IngestionSource src = selectedSource();
    if (src.id <= 0) return;

    auto* dlg = new SourceConfigDialog(m_apiClient, this);
    dlg->setSource(src);
    if (dlg->exec() == QDialog::Accepted) {
        m_apiClient->updateIngestionSource(src.id, dlg->getSource().toJson());
    }
    dlg->deleteLater();
}

void IngestionPage::onDeleteSourceClicked()
{
    const int id = selectedSourceId();
    if (id <= 0) return;

    auto ret = QMessageBox::question(this, "删除数据源",
                                      "确认删除该数据源及其任务日志？\n此操作不可撤销。",
                                      QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        m_statusLabel->setText("删除中...");
        m_apiClient->deleteIngestionSource(id);
    }
}

void IngestionPage::onTestSourceClicked()
{
    const int id = selectedSourceId();
    if (id > 0) {
        m_apiClient->testIngestionSource(id);
        m_statusLabel->setText("测试连接中...");
    }
}

void IngestionPage::onSyncSourceClicked()
{
    const int id = selectedSourceId();
    if (id > 0) {
        m_apiClient->syncIngestionSource(id);
        m_statusLabel->setText("同步任务已提交...");
    }
}

void IngestionPage::onSourceSelectionChanged()
{
    const bool hasSelection = !m_sourceTable->selectedItems().isEmpty();
    m_editBtn->setEnabled(hasSelection);
    m_deleteBtn->setEnabled(hasSelection);
    m_testBtn->setEnabled(hasSelection);
    m_syncBtn->setEnabled(hasSelection);
    m_uploadCsvBtn->setEnabled(hasSelection);

    if (hasSelection) {
        loadLogs(selectedSourceId());
    }
}

void IngestionPage::onIngestionSourcesFinished(const ApiResponse& response)
{
    m_statusLabel->setText("");
    if (!response.isSuccess()) return;

    m_sources.clear();
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        m_sources << IngestionSource::fromJson(v.toObject());
    }
    populateSourceTable(m_sources);
    loadLogs();
}

void IngestionPage::onIngestionLogsFinished(const ApiResponse& response)
{
    if (!response.isSuccess()) return;

    QList<IngestionTaskLog> logs;
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        logs << IngestionTaskLog::fromJson(v.toObject());
    }
    m_qualityWidget->setLogs(logs);
}

void IngestionPage::onCreateSourceFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setText("新增成功");
        loadSources();
    } else {
        m_statusLabel->setText("新增失败：" + response.message);
    }
}

void IngestionPage::onUpdateSourceFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setText("更新成功");
        loadSources();
    } else {
        m_statusLabel->setText("更新失败：" + response.message);
    }
}

void IngestionPage::onTestSourceFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setStyleSheet("color:#10B981;");
        m_statusLabel->setText("✓ 连接测试成功");
    } else {
        m_statusLabel->setStyleSheet("color:#EF4444;");
        m_statusLabel->setText("✗ 连接失败：" + response.message);
    }
    QTimer::singleShot(3000, this, [this]() {
        m_statusLabel->setStyleSheet("");
        m_statusLabel->setText("");
    });
}

void IngestionPage::onSyncSourceFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        auto data = response.data;
        QString status = data["status"].toString();
        QString message = data["message"].toString();

        if (status == "success" || status == "completed") {
            m_statusLabel->setStyleSheet("color:#10B981;");
            m_statusLabel->setText("✓ 同步成功：" + message);
        } else {
            m_statusLabel->setStyleSheet("color:#EF4444;");
            m_statusLabel->setText("✗ 同步失败：" + message);
        }

        QTimer::singleShot(5000, this, [this]() {
            m_statusLabel->setStyleSheet("");
            m_statusLabel->setText("");
        });

        // 刷新数据源列表和统计
        loadSources();
        loadStats();
    } else {
        m_statusLabel->setStyleSheet("color:#EF4444;");
        m_statusLabel->setText("同步失败：" + response.message);
    }
}

void IngestionPage::onDeleteSourceFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setStyleSheet("color:#10B981;");
        m_statusLabel->setText("✓ 数据源已删除");
        loadSources();
        loadStats();
    } else {
        m_statusLabel->setStyleSheet("color:#EF4444;");
        m_statusLabel->setText("删除失败：" + response.message);
    }
    QTimer::singleShot(3000, this, [this]() {
        m_statusLabel->setStyleSheet("");
        m_statusLabel->setText("");
    });
}

void IngestionPage::onIngestionStatsFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        updateStatsCards(response.data);
    }
}

void IngestionPage::onRefreshStatsClicked()
{
    m_statusLabel->setText("刷新统计...");
    loadStats();
    QTimer::singleShot(500, this, [this]() {
        m_statusLabel->setText("");
    });
}

void IngestionPage::populateSourceTable(const QList<IngestionSource>& sources)
{
    m_sourceTable->setRowCount(sources.size());
    for (int row = 0; row < sources.size(); ++row) {
        const auto& src = sources.at(row);
        m_sourceTable->setItem(row, 0, new QTableWidgetItem(QString::number(src.id)));
        m_sourceTable->setItem(row, 1, new QTableWidgetItem(src.name));

        using DbType = Constants::DbType;
        QString typeStr;
        switch (src.dbType) {
        case DbType::MySQL:      typeStr = "MySQL";      break;
        case DbType::Oracle:     typeStr = "Oracle";     break;
        case DbType::PostgreSQL: typeStr = "PostgreSQL"; break;
        case DbType::REST:       typeStr = "REST";       break;
        default:                 typeStr = "Unknown";    break;
        }
        m_sourceTable->setItem(row, 2, new QTableWidgetItem(typeStr));

        auto* statusItem = new QTableWidgetItem(src.status);
        if (src.status == "active") {
            statusItem->setForeground(QColor("#10B981"));
        } else if (src.status == "error") {
            statusItem->setForeground(QColor("#EF4444"));
        }
        m_sourceTable->setItem(row, 3, statusItem);
        m_sourceTable->setItem(row, 4, new QTableWidgetItem(src.lastSyncTime));
        m_sourceTable->setItem(row, 5, new QTableWidgetItem(
            src.recordCount > 0 ? QString::number(src.recordCount) : "--"));
    }
}

int IngestionPage::selectedSourceId() const
{
    const auto items = m_sourceTable->selectedItems();
    if (items.isEmpty()) return 0;
    const int row = items.first()->row();
    if (row < m_sources.size()) return m_sources.at(row).id;
    return 0;
}

IngestionSource IngestionPage::selectedSource() const
{
    const auto items = m_sourceTable->selectedItems();
    if (items.isEmpty()) return {};
    const int row = items.first()->row();
    if (row < m_sources.size()) return m_sources.at(row);
    return {};
}


// ============================================================
// P1-5: CSV 上传
// ============================================================
void IngestionPage::onUploadCsvClicked()
{
    int sourceId = selectedSourceId();
    if (sourceId == 0) {
        QMessageBox::warning(this, "提示", "请先选择数据源");
        return;
    }

    QString filePath = QFileDialog::getOpenFileName(
        this, "选择CSV文件", "", "CSV文件 (*.csv);;所有文件 (*.*)");
    if (filePath.isEmpty()) return;

    m_statusLabel->setText("正在上传CSV...");
    m_uploadCsvBtn->setEnabled(false);
    m_apiClient->uploadCsv(sourceId, filePath);
}

void IngestionPage::onUploadCsvFinished(const ApiResponse& response)
{
    m_uploadCsvBtn->setEnabled(selectedSourceId() > 0);
    if (response.isSuccess()) {
        QJsonObject data = response.data;
        int inserted = data["inserted"].toInt();
        m_statusLabel->setText(QString("CSV上传成功！导入 %1 条记录").arg(inserted));
        QMessageBox::information(this, "上传成功",
            QString("CSV文件上传并导入成功\n共导入 %1 条记录").arg(inserted));
        loadStats();
        loadLogs(selectedSourceId());
    } else {
        m_statusLabel->setText("上传失败：" + response.message);
        QMessageBox::warning(this, "上传失败", response.message);
    }
}
