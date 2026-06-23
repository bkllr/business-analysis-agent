#include "UserManageWidget.h"
#include <QHeaderView>
#include <QJsonArray>
#include <QInputDialog>
#include <QMessageBox>

UserManageWidget::UserManageWidget(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
{
    setupUi();
    connect(m_apiClient, &IApiClient::usersFinished,
            this, &UserManageWidget::onUsersFinished);
    connect(m_apiClient, &IApiClient::updateUserRoleFinished,
            this, &UserManageWidget::onUpdateRoleFinished);
    connect(m_apiClient, &IApiClient::updateUserGeoFinished,
            this, &UserManageWidget::onUpdateGeoFinished);
}

void UserManageWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 8, 0, 0);
    layout->setSpacing(8);

    // 搜索行
    auto* searchRow = new QWidget(this);
    auto* searchLayout = new QHBoxLayout(searchRow);
    searchLayout->setContentsMargins(0, 0, 0, 0);
    searchLayout->setSpacing(8);

    m_searchEdit = new QLineEdit(searchRow);
    m_searchEdit->setPlaceholderText("搜索用户名...");
    m_searchEdit->setFixedWidth(200);
    m_searchEdit->setFixedHeight(32);
    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &UserManageWidget::onSearchTextChanged);

    auto* refreshBtn = new QPushButton("刷新", searchRow);
    refreshBtn->setObjectName("btnSecondary");
    refreshBtn->setFixedHeight(32);
    connect(refreshBtn, &QPushButton::clicked, this, &UserManageWidget::loadUsers);

    m_statusLabel = new QLabel("", searchRow);
    m_statusLabel->setObjectName("hintText");

    searchLayout->addWidget(m_searchEdit);
    searchLayout->addWidget(refreshBtn);
    searchLayout->addStretch();
    searchLayout->addWidget(m_statusLabel);
    layout->addWidget(searchRow);

    // 用户表格
    m_table = new QTableWidget(this);
    m_table->setObjectName("dataTable");
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({"ID", "用户名", "显示名", "角色", "创建时间", "角色修改", "地理权限"});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 50);
    m_table->setColumnWidth(1, 120);
    m_table->setColumnWidth(3, 110);
    m_table->setColumnWidth(4, 140);
    m_table->setColumnWidth(5, 160);
    m_table->setColumnWidth(6, 80);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setDefaultSectionSize(40);
    m_table->verticalHeader()->setVisible(false);
    layout->addWidget(m_table);
}

void UserManageWidget::loadUsers()
{
    m_statusLabel->setText("加载中...");
    m_apiClient->getUsers();
}

void UserManageWidget::onUsersFinished(const ApiResponse& response)
{
    m_statusLabel->setText("");
    if (!response.isSuccess()) return;

    m_allUsers.clear();
    const auto arr = response.data["items"].toArray();
    for (const auto& v : arr) {
        UserModel u;
        const auto obj = v.toObject();
        u.id          = obj["id"].toInt();
        u.username    = obj["username"].toString();
        u.displayName = obj["display_name"].toString();
        u.role        = Constants::stringToRole(obj["role"].toString());
        u.createdAt   = obj["created_at"].toString();
        // 解析地理权限
        const auto pArr = obj["province_codes"].toArray();
        for (const auto& v : pArr) u.provinceCodes << v.toString();
        const auto cArr = obj["city_codes"].toArray();
        for (const auto& v : cArr) u.cityCodes << v.toString();
        m_allUsers << u;
    }
    populateTable(m_allUsers);
}

void UserManageWidget::onSearchTextChanged(const QString& text)
{
    if (text.isEmpty()) {
        populateTable(m_allUsers);
        return;
    }
    QList<UserModel> filtered;
    for (const auto& u : m_allUsers) {
        if (u.username.contains(text, Qt::CaseInsensitive)
            || u.displayName.contains(text, Qt::CaseInsensitive)) {
            filtered << u;
        }
    }
    populateTable(filtered);
}

void UserManageWidget::onRoleChangeClicked(int userId, const QString& newRole)
{
    m_apiClient->updateUserRole(userId, newRole);
    m_statusLabel->setText("保存中...");
}

void UserManageWidget::onUpdateRoleFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setText("角色更新成功");
        loadUsers();
    } else {
        m_statusLabel->setText("更新失败：" + response.message);
    }
}

void UserManageWidget::onUpdateGeoFinished(const ApiResponse& response)
{
    if (response.isSuccess()) {
        m_statusLabel->setText("地理权限更新成功");
        loadUsers();
    } else {
        m_statusLabel->setText("更新失败：" + response.message);
    }
}

void UserManageWidget::onEditGeoClicked(int userId, const QString& username,
                                         const QStringList& provinces, const QStringList& cities)
{
    // 省份编码编辑
    bool ok;
    QString provStr = QInputDialog::getText(this, "编辑地理权限 - " + username,
        "省份编码（逗号分隔，如 JS,ZJ,SH）：",
        QLineEdit::Normal, provinces.join(","), &ok);
    if (!ok) return;

    // 地市编码编辑
    QString cityStr = QInputDialog::getText(this, "编辑地理权限 - " + username,
        "地市编码（逗号分隔，如 NJ,SZ,HD）：",
        QLineEdit::Normal, cities.join(","), &ok);
    if (!ok) return;

    QStringList provList, cityList;
    for (const auto& s : provStr.split(",", Qt::SkipEmptyParts))
        provList << s.trimmed();
    for (const auto& s : cityStr.split(",", Qt::SkipEmptyParts))
        cityList << s.trimmed();

    m_apiClient->updateUserGeo(userId, provList, cityList);
    m_statusLabel->setText("保存中...");
}

void UserManageWidget::populateTable(const QList<UserModel>& users)
{
    m_table->setRowCount(users.size());
    for (int row = 0; row < users.size(); ++row) {
        const auto& u = users.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(u.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(u.username));
        m_table->setItem(row, 2, new QTableWidgetItem(u.displayName));
        m_table->setItem(row, 3, new QTableWidgetItem(u.roleDisplayName()));
        m_table->setItem(row, 4, new QTableWidgetItem(u.createdAt));

        // 角色下拉修改
        auto* roleCombo = new QComboBox(m_table);
        roleCombo->setFixedHeight(28);
        roleCombo->setStyleSheet(
            "QComboBox { border:1px solid #d1d5db; border-radius:4px; padding:2px 8px; font-size:12px;"
            " min-height:0px; max-height:26px; }"
            "QComboBox::drop-down { border:none; width:20px; }"
            "QComboBox::down-arrow { image:none; border-left:4px solid transparent; border-right:4px solid transparent; border-top:5px solid #6b7280; margin-right:6px; }"
        );
        roleCombo->addItem("集团管理员",  "group_admin");
        roleCombo->addItem("指标管理员",  "indicator_admin");
        roleCombo->addItem("平台管理员",  "platform_admin");
        roleCombo->addItem("省级业务人员","province_biz");
        roleCombo->addItem("地市业务人员","city_biz");
        roleCombo->addItem("运维管理员",  "ops_admin");

        // 选中当前角色（使用 snake_case 匹配后端枚举值）
        QString curRole;
        switch (u.role) {
        case Constants::Role::GroupAdmin:     curRole = "group_admin";     break;
        case Constants::Role::IndicatorAdmin: curRole = "indicator_admin"; break;
        case Constants::Role::PlatformAdmin:  curRole = "platform_admin";  break;
        case Constants::Role::ProvinceBiz:    curRole = "province_biz";    break;
        case Constants::Role::CityBiz:       curRole = "city_biz";        break;
        case Constants::Role::OpsAdmin:       curRole = "ops_admin";       break;
        default: curRole = ""; break;
        }
        for (int i = 0; i < roleCombo->count(); ++i) {
            if (roleCombo->itemData(i).toString() == curRole) {
                roleCombo->setCurrentIndex(i);
                break;
            }
        }

        const int uid = u.id;
        connect(roleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this, uid, roleCombo](int) {
                    onRoleChangeClicked(uid, roleCombo->currentData().toString());
                });
        m_table->setCellWidget(row, 5, roleCombo);

        // 地理权限编辑按钮
        auto* geoBtn = new QPushButton("编辑", m_table);
        geoBtn->setFixedSize(44, 22);
        geoBtn->setCursor(Qt::PointingHandCursor);
        geoBtn->setStyleSheet(
            "QPushButton { background:#3b82f6; color:#fff; border:none; border-radius:3px;"
            " font-size:11px; padding:0; min-height:0; max-height:22px; }"
            "QPushButton:hover { background:#2563eb; }");
        const QString uname = u.username;
        const QStringList provs = u.provinceCodes;
        const QStringList cits = u.cityCodes;
        connect(geoBtn, &QPushButton::clicked, this,
                [this, uid, uname, provs, cits]() {
                    onEditGeoClicked(uid, uname, provs, cits);
                });
        auto* geoContainer = new QWidget(m_table);
        auto* gl = new QHBoxLayout(geoContainer);
        gl->setContentsMargins(0, 0, 0, 0);
        gl->setAlignment(Qt::AlignCenter);
        gl->addWidget(geoBtn);
        m_table->setCellWidget(row, 6, geoContainer);
    }
}
