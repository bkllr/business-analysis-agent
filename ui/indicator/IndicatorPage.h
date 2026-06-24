#pragma once
#include <QWidget>
#include <QSplitter>
#include <QTabWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/auth/UserModel.h"
#include "../../core/models/IndicatorDef.h"
#include "../../core/models/IndicatorCategory.h"

class IndicatorTree;
class IndicatorDetail;
class AssetCatalogWidget;

// ============================================================
// IndicatorPage - 指标管理页面
// 标签页：指标管理（分类树+详情）/ 数据资产目录
// ============================================================
class IndicatorPage : public QWidget
{
    Q_OBJECT
public:
    explicit IndicatorPage(IApiClient* apiClient, QWidget* parent = nullptr);

    void setCurrentUser(const UserModel& user);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onIndicatorsFinished(const ApiResponse& response);
    void onCategoriesFinished(const ApiResponse& response);
    void onCatalogFinished(const ApiResponse& response);
    void onIndicatorSelected(const IndicatorDef& indicator);
    void onSaveRequested(const IndicatorDef& indicator);
    void onUpdateIndicatorFinished(const ApiResponse& response);
    void onSearchTextChanged(const QString& text);
    void onCatalogSearchTextChanged(const QString& text);

private:
    void setupUi();
    void loadData();
    void loadCatalog();

    IApiClient*      m_apiClient;
    UserModel        m_currentUser;

    // 标签页
    QTabWidget*      m_tabWidget   = nullptr;
    QWidget*         m_mgmtTab     = nullptr;  // 指标管理页
    AssetCatalogWidget* m_catalogWidget = nullptr;  // 数据资产目录页

    // 指标管理页组件
    IndicatorTree*   m_tree       = nullptr;
    IndicatorDetail* m_detail     = nullptr;
    QLineEdit*       m_searchEdit  = nullptr;
    QLabel*          m_statusLabel = nullptr;

    // 目录页搜索
    QLineEdit*       m_catalogSearchEdit = nullptr;

    QList<IndicatorDef>      m_allIndicators;
    QList<IndicatorCategory> m_categories;
    bool                     m_dataLoaded = false;
};
