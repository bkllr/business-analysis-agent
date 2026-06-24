TEMPLATE = lib
TARGET = ui
CONFIG += c++17 staticlib
QT += widgets charts

INCLUDEPATH += $$PWD/../core $$PWD

HEADERS += \
    common/FlowLayout.h \
    mainwindow/MainWindow.h \
    login/LoginDialog.h \
    dashboard/DashboardPage.h \
    chat/ChatPage.h \
    chat/ChatBubble.h \
    chat/ChartWidget.h \
    chat/SuggestionBar.h \
    analysis/AnalysisPage.h \
    analysis/AnalysisCard.h \
    analysis/TrendChart.h \
    analysis/RankingTable.h \
    indicator/IndicatorPage.h \
    indicator/IndicatorTree.h \
    indicator/IndicatorDetail.h \
    indicator/AssetCatalogWidget.h \
    ingestion/IngestionPage.h \
    ingestion/SourceConfigDialog.h \
    ingestion/QualityCheckWidget.h \
    report/ReportPage.h \
    admin/AdminPage.h \
    admin/UserManageWidget.h \
    admin/AuditLogWidget.h \
    admin/TaskMonitorWidget.h

SOURCES += \
    common/FlowLayout.cpp \
    mainwindow/MainWindow.cpp \
    login/LoginDialog.cpp \
    dashboard/DashboardPage.cpp \
    chat/ChatPage.cpp \
    chat/ChatBubble.cpp \
    chat/ChartWidget.cpp \
    chat/SuggestionBar.cpp \
    analysis/AnalysisPage.cpp \
    analysis/AnalysisCard.cpp \
    analysis/TrendChart.cpp \
    analysis/RankingTable.cpp \
    indicator/IndicatorPage.cpp \
    indicator/IndicatorTree.cpp \
    indicator/IndicatorDetail.cpp \
    indicator/AssetCatalogWidget.cpp \
    ingestion/IngestionPage.cpp \
    ingestion/SourceConfigDialog.cpp \
    ingestion/QualityCheckWidget.cpp \
    report/ReportPage.cpp \
    admin/AdminPage.cpp \
    admin/UserManageWidget.cpp \
    admin/AuditLogWidget.cpp \
    admin/TaskMonitorWidget.cpp

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
