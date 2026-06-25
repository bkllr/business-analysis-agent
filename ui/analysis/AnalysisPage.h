#pragma once
#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QLabel>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/models/AnalysisResult.h"

class AnalysisCard;
class TrendChart;
class RankingTable;

// ============================================================
// AnalysisPage - 智能分析页面
// 上方：指标选择 + 时间范围 + 分析类型
// 下方：结果区（卡片/趋势图/排名表）
// ============================================================
class AnalysisPage : public QWidget
{
    Q_OBJECT
public:
    explicit AnalysisPage(IApiClient* apiClient, QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onAnalyzeClicked();
    void onAnalyzeFinished(const ApiResponse& response);
    void onIndicatorsFinished(const ApiResponse& response);
    void onAnalysisTypeChanged(const QString& type);
    void onRootCauseClicked();
    void onRootCauseFinished(const ApiResponse& response);
    void onTopicSelected();
    void onTopicAnalysisFinished(const ApiResponse& response);

private:
    void setupUi();
    void loadIndicators();
    void loadTopics();
    void updateCityCombo(const QString& provinceCode);
    void showYoYResult(const AnalysisResult& result);
    void showTrendResult(const AnalysisResult& result);
    void showRankingResult(const AnalysisResult& result);
    void showRootCauseResult(const QJsonObject& data);
    void clearResults();
    void setLoading(bool loading);

    IApiClient*     m_apiClient;

    // 控件
    QComboBox*      m_indicatorCombo  = nullptr;
    QComboBox*      m_periodCombo     = nullptr;
    QComboBox*      m_provinceCombo   = nullptr;
    QComboBox*      m_cityCombo      = nullptr;
    QPushButton*    m_yoyBtn          = nullptr;
    QPushButton*    m_momBtn          = nullptr;
    QPushButton*    m_trendBtn        = nullptr;
    QPushButton*    m_rankBtn         = nullptr;
    QPushButton*    m_anomalyBtn      = nullptr;
    QPushButton*    m_rootCauseBtn    = nullptr;
    QPushButton*    m_analyzeBtn      = nullptr;
    QComboBox*      m_topicCombo      = nullptr;
    QLabel*         m_loadingLabel    = nullptr;

    // 结果区
    QScrollArea*    m_resultScroll    = nullptr;
    QWidget*        m_resultContent   = nullptr;
    QVBoxLayout*    m_resultLayout    = nullptr;
    TrendChart*     m_trendChart      = nullptr;
    RankingTable*   m_rankingTable    = nullptr;
    QTableWidget*   m_rootCauseTable  = nullptr;
    QLabel*         m_emptyHint       = nullptr;

    QString         m_currentType    = "yoy";  // yoy|mom|trend|ranking|anomaly
    bool            m_isLoading      = false;
    bool            m_dataLoaded     = false;
};
