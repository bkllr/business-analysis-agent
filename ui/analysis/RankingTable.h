#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include "../../core/models/AnalysisResult.h"

// ============================================================
// RankingTable - 排名表格组件
// 列：排名 | 区域/指标 | 当期值 | 变化率 | 异常标记
// 支持升降序切换
// ============================================================
class RankingTable : public QWidget
{
    Q_OBJECT
public:
    explicit RankingTable(QWidget* parent = nullptr);
    void setData(const AnalysisResult& result);
    void clear();

private slots:
    void onSortAscending();
    void onSortDescending();

private:
    void populateTable(const QList<AnalysisItem>& items, const QString& unit);

    QVBoxLayout*    m_layout    = nullptr;
    QTableWidget*   m_table     = nullptr;
    QPushButton*    m_ascBtn    = nullptr;
    QPushButton*    m_descBtn   = nullptr;
    QString         m_unit;
    QList<AnalysisItem> m_items;
};
