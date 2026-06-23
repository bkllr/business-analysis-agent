#pragma once
#include <QString>
#include <QMap>

// ============================================================
// MockDataProvider - Mock JSON 文件路径管理
// ============================================================
class MockDataProvider
{
public:
    static MockDataProvider* instance();

    // 获取指定 API 对应的 Mock JSON 文件路径（Qt资源路径）
    QString getPath(const QString& apiName) const;

    // 从资源文件加载 JSON 内容
    static QByteArray loadJson(const QString& resourcePath);

private:
    MockDataProvider();
    static MockDataProvider* s_instance;

    QMap<QString, QString> m_pathMap;
};
