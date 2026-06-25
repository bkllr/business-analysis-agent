#pragma once
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "../../core/models/IndicatorDef.h"
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/auth/UserModel.h"

// ============================================================
// IndicatorDetail - 右侧指标详情面板
// 展示指标全部字段，管理员可编辑
// ============================================================
class IndicatorDetail : public QWidget
{
    Q_OBJECT
public:
    explicit IndicatorDetail(IApiClient* apiClient, QWidget* parent = nullptr);

    void setIndicator(const IndicatorDef& indicator);
    void setEditable(bool editable);
    void loadLineage(const QString& code);
    void loadVersions(const QString& code);
    void clear();

signals:
    void saveRequested(const IndicatorDef& indicator);

private slots:
    void onEditClicked();
    void onSaveClicked();
    void onCancelClicked();
    void onLineageLoaded(const ApiResponse& response);
    void onVersionsLoaded(const ApiResponse& response);

private:
    void setupUi();
    IndicatorDef gatherFormData() const;
    void setReadOnly(bool ro);

    QFormLayout*  m_formLayout  = nullptr;
    QLineEdit*    m_nameEdit    = nullptr;
    QLineEdit*    m_codeEdit    = nullptr;
    QLineEdit*    m_unitEdit    = nullptr;
    QLineEdit*    m_categoryEdit= nullptr;
    QTextEdit*    m_sourceEdit  = nullptr;
    QTextEdit*    m_calcEdit    = nullptr;
    QLineEdit*    m_deptEdit    = nullptr;
    QLabel*       m_updateLabel = nullptr;
    QPushButton*  m_editBtn     = nullptr;
    QPushButton*  m_saveBtn     = nullptr;
    QPushButton*  m_cancelBtn   = nullptr;

    IndicatorDef  m_current;
    IApiClient*    m_apiClient  = nullptr;
    QTabWidget*    m_tabWidget  = nullptr;
    QTableWidget*  m_lineageTable  = nullptr;
    QTableWidget*  m_versionTable  = nullptr;
    QLabel*        m_lineageHint   = nullptr;
    QLabel*        m_versionHint   = nullptr;
    bool           m_editable = false;
    bool           m_editing  = false;
};
