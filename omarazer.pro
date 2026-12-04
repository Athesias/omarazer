QT += core gui qml quick quickcontrols2 dbus svg

CONFIG += c++17 release
TARGET = omarazer
TEMPLATE = app

HEADERS += \
    src/alert.h \
    src/backend.h \
    src/cli.h \
    src/cycle.h \
    src/inputlistener.h \
    src/keycodes.h \
    src/lightingservice.h \
    src/macros.h \
    src/razerdevice.h \
    src/remapper.h \
    src/store.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/alert.cpp \
    src/backend.cpp \
    src/cli.cpp \
    src/cycle.cpp \
    src/inputlistener.cpp \
    src/keycodes.cpp \
    src/keycodes_table.cpp \
    src/lightingservice.cpp \
    src/macros.cpp \
    src/razerdevice.cpp \
    src/remapper.cpp \
    src/store.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
