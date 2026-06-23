TEMPLATE = app
TARGET = BusinessAnalysisAgent
CONFIG += c++17
QT += widgets network charts

INCLUDEPATH += \
    $$PWD/../core \
    $$PWD/../ui \
    $$PWD/../mock

CONFIG(release, debug|release) {
    LIBS += -L$$OUT_PWD/../ui/release -lui \
            -L$$OUT_PWD/../mock/release -lmock \
            -L$$OUT_PWD/../core/release -lcore
} else {
    LIBS += -L$$OUT_PWD/../ui/debug -lui \
            -L$$OUT_PWD/../mock/debug -lmock \
            -L$$OUT_PWD/../core/debug -lcore
}

SOURCES += main.cpp

RESOURCES += resources/resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
