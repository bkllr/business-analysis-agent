#include "RankingTable.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QLabel>
#include <algorithm>

RankingTable::RankingTable(QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(8);

    // 排序按钮行
    auto* btnRow = new QWidget(this);
    auto* btnLayout = new QHBoxLayout(btnRow);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(8);

    auto* sortLabel = new QLabel("排序：", btnRow);
    m_ascBtn  = new QPushButton("升序 ↑", btnRow);
    m_descBtn = new QPushButton("降序 ↓", btnRow);
    m_ascBtn->setObjectName("btnSecondary");
    m_descBtn->setObjectName("btnSecondary");
    m_ascBtn->setFixedHeight(28);
    m_descBtn->setFixedHeight(28);

    connect(m_ascBtn,  &QPushButton::clicked, this, &RankingTable::onSortAscending);
    connect(m_descBtn, &QPushButton::clicked, this, &RankingTable::onSortDescending);

    btnLayout->addWidget(sortLabel);
    btnLayout->addWidget(m_ascBtn);
    btnLayout->addWidget(m_descBtn);
    btnLayout->addStretch();
    m_layout->addWidget(btnRow);

    // 表格
    m_table = new QTableWidget(this);
    m_table->setObjectName("dataTable");
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"排名", "区域/指标", "当期值", "变化率", "异常标记"});
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->setColumnWidth(0, 60);
    m_table->setColumnWidth(2, 120);
    m_table->setColumnWidth(3, 100);
    m_table->setColumnWidth(4, 80);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_layout->addWidget(m_table);
}

void RankingTable::setData(const AnalysisResult& result)
{
    m_unit  = result.unit;
    m_items = result.items;
    populateTable(m_items, m_unit);
}

void RankingTable::clear()
{
    m_table->setRowCount(0);
    m_items.clear();
}

void RankingTable::onSortAscending()
{
    auto sorted = m_items;
    std::sort(sorted.begin(), sorted.end(), [](const AnalysisItem& a, const AnalysisItem& b) {
        return a.current < b.current;
    });
    populateTable(sorted, m_unit);
}

void RankingTable::onSortDescending()
{
    auto sorted = m_items;
    std::sort(sorted.begin(), sorted.end(), [](const AnalysisItem& a, const AnalysisItem& b) {
        return a.current > b.current;
    });
    populateTable(sorted, m_unit);
}

void RankingTable::populateTable(const QList<AnalysisItem>& items, const QString& unit)
{
    m_table->setRowCount(items.size());

    using AnomalyFlag = Constants::AnomalyFlag;

    for (int row = 0; row < items.size(); ++row) {
        const auto& item = items.at(row);

        // 排名
        auto* rankItem = new QTableWidgetItem(
            item.rank > 0 ? QString::number(item.rank) : QString::number(row + 1));
        rankItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, 0, rankItem);

        // 标签
        m_table->setItem(row, 1, new QTableWidgetItem(item.label));

        // 当期值
        auto* valItem = new QTableWidgetItem(
            QString::number(item.current, 'f', 2) + " " + unit);
        valItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(row, 2, valItem);

        // 变化率
        QString rateStr = (item.changeRate >= 0 ? "+" : "")
                          + QString::number(item.changeRate, 'f', 1) + "%";
        auto* rateItem = new QTableWidgetItem(rateStr);
        rateItem->setTextAlignment(Qt::AlignCenter);
        if (item.changeRate >= 0) {
            rateItem->setForeground(QColor("#10B981"));
        } else {
            rateItem->setForeground(QColor("#EF4444"));
        }
        m_table->setItem(row, 3, rateItem);

        // 异常标记
        QString flagStr;
        if      (item.anomalyFlag == AnomalyFlag::RedArrow)   flagStr = "▼ 下降";
        else if (item.anomalyFlag == AnomalyFlag::GreenArrow)  flagStr = "▲ 上升";
        auto* flagItem = new QTableWidgetItem(flagStr);
        flagItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, 4, flagItem);
    }
}
