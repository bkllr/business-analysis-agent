#pragma once
#include <QWidget>
#include <QSplitter>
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

// ============================================================
// IndicatorPage - 指标管理页面
// 左侧分类树 + 右侧详情面板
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
    void onIndicatorSelected(const IndicatorDef& indicator);
    void onSaveRequested(const IndicatorDef& indicator);
    void onUpdateIndicatorFinished(const ApiResponse& response);
    void onSearchTextChanged(const QString& text);

private:
    void setupUi();
    void loadData();

    IApiClient*      m_apiClient;
    UserModel        m_currentUser;

    IndicatorTree*   m_tree       = nullptr;
    IndicatorDetail* m_detail     = nullptr;
    QLineEdit*       m_searchEdit  = nullptr;
    QLabel*          m_statusLabel = nullptr;

    QList<IndicatorDef>      m_allIndicators;
    QList<IndicatorCategory> m_categories;
    bool                     m_dataLoaded = false;
};
