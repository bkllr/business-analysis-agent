TEMPLATE = lib
TARGET = mock
CONFIG += c++17 staticlib
QT += core

INCLUDEPATH += $$PWD/../core $$PWD

HEADERS += \
    MockApiClient.h \
    MockDataProvider.h

SOURCES += \
    MockApiClient.cpp \
    MockDataProvider.cpp

RESOURCES += \
    mock_resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
