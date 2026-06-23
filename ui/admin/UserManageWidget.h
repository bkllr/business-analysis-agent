#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"
#include "../../core/auth/UserModel.h"

// ============================================================
// UserManageWidget - 用户管理子面板
// 列表 + 角色修改 + 地理权限修改
// ============================================================
class UserManageWidget : public QWidget
{
    Q_OBJECT
public:
    explicit UserManageWidget(IApiClient* apiClient, QWidget* parent = nullptr);

    void loadUsers();

private slots:
    void onUsersFinished(const ApiResponse& response);
    void onRoleChangeClicked(int userId, const QString& newRole);
    void onUpdateRoleFinished(const ApiResponse& response);
    void onUpdateGeoFinished(const ApiResponse& response);
    void onSearchTextChanged(const QString& text);
    void onEditGeoClicked(int userId, const QString& username,
                          const QStringList& provinces, const QStringList& cities);

private:
    void setupUi();
    void populateTable(const QList<UserModel>& users);

    IApiClient*   m_apiClient;
    QTableWidget* m_table      = nullptr;
    QLineEdit*    m_searchEdit = nullptr;
    QLabel*       m_statusLabel= nullptr;

    QList<UserModel> m_allUsers;
};
