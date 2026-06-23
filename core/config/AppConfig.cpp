#include "AppConfig.h"
#include "Constants.h"
#include <QSettings>

AppConfig* AppConfig::s_instance = nullptr;

AppConfig* AppConfig::instance()
{
    if (!s_instance) {
        s_instance = new AppConfig();
        s_instance->load();
    }
    return s_instance;
}

AppConfig::AppConfig(QObject* parent)
    : QObject(parent)
    , m_baseUrl(Constants::Defaults::BASE_URL)
    , m_apiTimeoutMs(Constants::Defaults::API_TIMEOUT_MS)
    , m_useMock(false)  // 默认连接真实服务端
{
}

void AppConfig::load()
{
    QSettings settings("BusinessAnalysisAgent", "config");
    m_baseUrl      = settings.value("api/base_url",    Constants::Defaults::BASE_URL).toString();
    m_apiTimeoutMs = settings.value("api/timeout_ms",  Constants::Defaults::API_TIMEOUT_MS).toInt();
    // 默认连接真实服务端，可用 --mock 参数切换
#ifdef QT_DEBUG
    m_useMock = settings.value("api/use_mock", false).toBool();
#else
    m_useMock = settings.value("api/use_mock", false).toBool();
#endif
}

void AppConfig::save()
{
    QSettings settings("BusinessAnalysisAgent", "config");
    settings.setValue("api/base_url",   m_baseUrl);
    settings.setValue("api/timeout_ms", m_apiTimeoutMs);
    settings.setValue("api/use_mock",   m_useMock);
}

void AppConfig::initFromArgs(const QStringList& args)
{
    if (args.contains("--mock")) {
        m_useMock = true;
    } else if (args.contains("--no-mock")) {
        m_useMock = false;
    }
    // --server=http://...
    for (const QString& arg : args) {
        if (arg.startsWith("--server=")) {
            m_baseUrl = arg.mid(9);
        }
    }
}

QString AppConfig::baseUrl() const       { return m_baseUrl; }
void AppConfig::setBaseUrl(const QString& url) { m_baseUrl = url; }

int  AppConfig::apiTimeoutMs() const     { return m_apiTimeoutMs; }
void AppConfig::setApiTimeoutMs(int ms)  { m_apiTimeoutMs = ms; }

bool AppConfig::useMock() const          { return m_useMock; }
void AppConfig::setUseMock(bool use)     { m_useMock = use; }
