#pragma once
#include <QWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include "../../core/models/IndicatorDef.h"
#include "../../core/models/IndicatorCategory.h"

// ============================================================
// IndicatorTree - 左侧指标分类树
// ============================================================
class IndicatorTree : public QWidget
{
    Q_OBJECT
public:
    explicit IndicatorTree(QWidget* parent = nullptr);

    void setCategories(const QList<IndicatorCategory>& categories);
    void setIndicators(const QList<IndicatorDef>& indicators);
    void clear();

signals:
    void indicatorSelected(const IndicatorDef& indicator);
    void categorySelected(const QString& categoryCode);

private slots:
    void onItemClicked(QTreeWidgetItem* item, int column);

private:
    void buildTree(const QList<IndicatorCategory>& categories,
                   const QList<IndicatorDef>& indicators);

    QVBoxLayout*    m_layout = nullptr;
    QTreeWidget*    m_tree   = nullptr;

    QList<IndicatorDef>      m_indicators;
    QList<IndicatorCategory> m_categories;

    // itemData role - 存放 indicator code 或 category code
    static const int CodeRole = Qt::UserRole;
    static const int TypeRole = Qt::UserRole + 1; // "category" | "indicator"
};
