#pragma once
#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QJsonObject>
#include <QJsonArray>

// ============================================================
// AssetCatalogWidget - 数据资产目录视图
// IM-05: 按主题域展示指标数据、业务主题数据及分析数据集
// ============================================================
class AssetCatalogWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AssetCatalogWidget(QWidget* parent = nullptr);

    /// 加载目录数据（JSON格式，对应 GET /api/indicators/catalog 响应）
    void loadCatalog(const QJsonObject& data);
    void clear();

signals:
    void searchRequested(const QString& keyword);

private:
    void setupUi();
    QWidget* createCategorySection(const QJsonObject& category);
    QWidget* createIndicatorCard(const QJsonObject& indicator);

    QScrollArea*  m_scrollArea    = nullptr;
    QWidget*      m_scrollContent = nullptr;
    QVBoxLayout*  m_contentLayout = nullptr;
    QLabel*       m_summaryLabel  = nullptr;
    QLabel*       m_emptyHint     = nullptr;
};
