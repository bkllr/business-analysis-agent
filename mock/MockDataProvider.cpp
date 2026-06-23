#include "MockDataProvider.h"
#include <QFile>

MockDataProvider* MockDataProvider::s_instance = nullptr;

MockDataProvider* MockDataProvider::instance()
{
    if (!s_instance) s_instance = new MockDataProvider();
    return s_instance;
}

MockDataProvider::MockDataProvider()
{
    // API名称 → Mock JSON 资源路径
    m_pathMap["login"]               = ":/mock/mock_data/login_response.json";
    m_pathMap["login_province"]      = ":/mock/mock_data/login_province.json";
    m_pathMap["naturalQuery"]        = ":/mock/mock_data/chat_simple.json";
    m_pathMap["naturalQueryComplex"] = ":/mock/mock_data/chat_complex.json";
    m_pathMap["analyze_yoy"]         = ":/mock/mock_data/analysis_yoy.json";
    m_pathMap["analyze_mom"]         = ":/mock/mock_data/analysis_yoy.json";  // 复用同比数据
    m_pathMap["analyze_trend"]       = ":/mock/mock_data/analysis_trend.json";
    m_pathMap["analyze_ranking"]     = ":/mock/mock_data/analysis_ranking.json";
    m_pathMap["analyze_anomaly"]     = ":/mock/mock_data/analysis_yoy.json";
    m_pathMap["indicators"]          = ":/mock/mock_data/indicators.json";
    m_pathMap["indicatorCategories"] = ":/mock/mock_data/indicator_categories.json";
    m_pathMap["ingestionSources"]    = ":/mock/mock_data/ingestion_sources.json";
    m_pathMap["ingestionLogs"]       = ":/mock/mock_data/ingestion_logs.json";
    m_pathMap["reports"]             = ":/mock/mock_data/reports.json";
    m_pathMap["auditLogs"]           = ":/mock/mock_data/audit_logs.json";
    m_pathMap["users"]               = ":/mock/mock_data/users.json";
}

QString MockDataProvider::getPath(const QString& apiName) const
{
    return m_pathMap.value(apiName, ":/mock/mock_data/login_response.json");
}

QByteArray MockDataProvider::loadJson(const QString& resourcePath)
{
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return R"({"code":500,"message":"Mock文件加载失败","data":null})";
    }
    return file.readAll();
}
