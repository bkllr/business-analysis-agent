#pragma once
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QFrame>
#include <QTimer>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/models/AnalysisResult.h"

class TrendChart;

// ============================================================
// KpiCard - 首页 KPI 大数字卡片
// ============================================================
class KpiCard : public QWidget
{
    Q_OBJECT
public:
    KpiCard(const QString& title,
            const QString& value,
            const QString& unit,
            double changeRate,
            QWidget* parent = nullptr);
    void update(const QString& value, double changeRate);

private:
    QLabel* m_valueLabel  = nullptr;
    QLabel* m_changeLabel = nullptr;
};

// ============================================================
// DashboardPage - 首页概览
// 4-6 个 KPI 卡片 + 总览趋势折线图
// ============================================================
class DashboardPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardPage(IApiClient* apiClient, QWidget* parent = nullptr);

    // 登录后调用以加载数据
    void refresh();

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onAnalyzeFinished(const ApiResponse& response);
    void onForecastFinished(const ApiResponse& response);

private:
    void setupUi();
    void loadData();

    struct KpiReq { QString code; int row; int col; QString unit; };

    IApiClient*  m_apiClient;

    QGridLayout* m_kpiGrid      = nullptr;
    TrendChart*  m_trendChart   = nullptr;
    QLabel*      m_loadingLabel = nullptr;

    QList<KpiReq> m_kpiRequests;
    int           m_pendingRequests = 0;
    bool          m_dataLoaded      = false;
};
