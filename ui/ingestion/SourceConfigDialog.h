#pragma once
#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include "../../core/models/IngestionSource.h"
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"

// ============================================================
// SourceConfigDialog - 数据源配置对话框
// 新增/编辑数据源，支持连接测试
// ============================================================
class SourceConfigDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SourceConfigDialog(IApiClient* apiClient,
                                 QWidget* parent = nullptr);

    // 编辑模式：传入已有数据源
    void setSource(const IngestionSource& source);

    IngestionSource getSource() const;

private slots:
    void onTestClicked();
    void onSaveClicked();
    void onTestFinished(const ApiResponse& response);
    void onDbTypeChanged(int index);

private:
    void setupUi();

    IApiClient*   m_apiClient;
    IngestionSource m_source;
    bool          m_isEdit = false;

    QComboBox*    m_typeCombo   = nullptr;
    QLineEdit*    m_nameEdit    = nullptr;
    QLineEdit*    m_hostEdit    = nullptr;
    QLineEdit*    m_portEdit    = nullptr;
    QLineEdit*    m_dbNameEdit  = nullptr;
    QLineEdit*    m_userEdit    = nullptr;
    QLineEdit*    m_passEdit    = nullptr;
    QLineEdit*    m_apiUrlEdit  = nullptr;
    QLabel*       m_apiUrlLabel = nullptr;
    QLabel*       m_testResult  = nullptr;
    QPushButton*  m_testBtn     = nullptr;
    QPushButton*  m_saveBtn     = nullptr;
};
