#pragma once
#include <QObject>
#include <QString>

class AppConfig : public QObject
{
    Q_OBJECT
public:
    static AppConfig* instance();

    // 服务端基础URL
    QString baseUrl() const;
    void setBaseUrl(const QString& url);

    // API超时时间（毫秒）
    int apiTimeoutMs() const;
    void setApiTimeoutMs(int ms);

    // 是否使用Mock数据
    bool useMock() const;
    void setUseMock(bool use);

    // 从命令行参数初始化（在main.cpp中调用）
    void initFromArgs(const QStringList& args);

    // 持久化保存配置
    void save();

    // 从QSettings加载配置
    void load();

private:
    explicit AppConfig(QObject* parent = nullptr);
    ~AppConfig() override = default;

    static AppConfig* s_instance;

    QString m_baseUrl;
    int     m_apiTimeoutMs;
    bool    m_useMock;
};
