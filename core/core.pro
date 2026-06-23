TEMPLATE = lib
TARGET = core
CONFIG += c++17 staticlib
QT += core network

INCLUDEPATH += $$PWD

HEADERS += \
    config/AppConfig.h \
    config/Constants.h \
    network/IApiClient.h \
    network/ApiResponse.h \
    network/ApiClient.h \
    network/RequestBuilder.h \
    auth/AuthManager.h \
    auth/TokenStorage.h \
    auth/UserModel.h \
    models/IndicatorDef.h \
    models/IndicatorCategory.h \
    models/ChartResult.h \
    models/AnalysisResult.h \
    models/IngestionSource.h \
    models/IngestionTaskLog.h \
    models/AuditLog.h \
    models/ReportTask.h

SOURCES += \
    config/AppConfig.cpp \
    network/ApiResponse.cpp \
    network/ApiClient.cpp \
    network/RequestBuilder.cpp \
    auth/AuthManager.cpp \
    auth/TokenStorage.cpp \
    auth/UserModel.cpp \
    models/IndicatorDef.cpp \
    models/IndicatorCategory.cpp \
    models/ChartResult.cpp \
    models/AnalysisResult.cpp \
    models/IngestionSource.cpp \
    models/IngestionTaskLog.cpp \
    models/AuditLog.cpp \
    models/ReportTask.cpp

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
