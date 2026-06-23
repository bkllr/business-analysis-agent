#include "IndicatorTree.h"

IndicatorTree::IndicatorTree(QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_tree = new QTreeWidget(this);
    m_tree->setObjectName("indicatorTree");
    m_tree->setHeaderHidden(true);
    m_tree->setIndentation(16);
    m_tree->setAnimated(true);

    connect(m_tree, &QTreeWidget::itemClicked,
            this, &IndicatorTree::onItemClicked);

    m_layout->addWidget(m_tree);
}

void IndicatorTree::clear()
{
    m_tree->clear();
    m_indicators.clear();
}

void IndicatorTree::setCategories(const QList<IndicatorCategory>& categories)
{
    m_categories = categories;
    buildTree(categories, m_indicators);
}

void IndicatorTree::setIndicators(const QList<IndicatorDef>& indicators)
{
    m_indicators = indicators;
    // 使用已缓存的分类重建树
    buildTree(m_categories, indicators);
}

void IndicatorTree::buildTree(const QList<IndicatorCategory>& categories,
                               const QList<IndicatorDef>& indicators)
{
    m_tree->clear();

    // 构建 code→item 映射
    QMap<QString, QTreeWidgetItem*> catItems;

    // 第一遍：创建分类节点（顶级）
    for (const auto& cat : categories) {
        if (cat.parentCode.isEmpty() || cat.level == 1) {
            auto* item = new QTreeWidgetItem(m_tree);
            item->setText(0, cat.name);
            item->setData(0, CodeRole, cat.code);
            item->setData(0, TypeRole, "category");
            catItems[cat.code] = item;
        }
    }

    // 第二遍：挂载子分类
    for (const auto& cat : categories) {
        if (!cat.parentCode.isEmpty() && cat.level > 1) {
            auto* parentItem = catItems.value(cat.parentCode, nullptr);
            if (!parentItem) {
                // 没有父节点，创建顶级
                parentItem = new QTreeWidgetItem(m_tree);
                parentItem->setText(0, cat.parentCode);
                catItems[cat.parentCode] = parentItem;
            }
            auto* item = new QTreeWidgetItem(parentItem);
            item->setText(0, cat.name);
            item->setData(0, CodeRole, cat.code);
            item->setData(0, TypeRole, "category");
            catItems[cat.code] = item;
        }
    }

    // 第三遍：挂载指标叶子节点
    for (const auto& ind : indicators) {
        auto* parentItem = catItems.value(ind.categoryCode, nullptr);
        if (!parentItem) {
            // 没找到分类节点，创建一个顶级"未分类"
            if (!catItems.contains("__uncategorized__")) {
                auto* unc = new QTreeWidgetItem(m_tree);
                unc->setText(0, "其他");
                catItems["__uncategorized__"] = unc;
            }
            parentItem = catItems["__uncategorized__"];
        }
        auto* item = new QTreeWidgetItem(parentItem);
        item->setText(0, ind.name);
        item->setData(0, CodeRole, ind.code);
        item->setData(0, TypeRole, "indicator");
    }

    m_tree->expandAll();
}

void IndicatorTree::onItemClicked(QTreeWidgetItem* item, int /*column*/)
{
    if (!item) return;
    const QString type = item->data(0, TypeRole).toString();
    const QString code = item->data(0, CodeRole).toString();

    if (type == "indicator") {
        // 找到对应 IndicatorDef
        for (const auto& ind : m_indicators) {
            if (ind.code == code) {
                emit indicatorSelected(ind);
                return;
            }
        }
    } else {
        emit categorySelected(code);
    }
}
