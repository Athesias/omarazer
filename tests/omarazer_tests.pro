QT += core gui quick quickcontrols2 testlib dbus
CONFIG += c++17 testcase
TARGET = omarazer_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/alert.h ../src/backend.h ../src/cycle.h ../src/lightingservice.h ../src/inputlistener.h ../src/keycodes.h ../src/macros.h ../src/razerdevice.h \
           ../src/remapper.h ../src/store.h ../src/theme.h ../src/translator.h
SOURCES += omarazer_tests.cpp ../src/alert.cpp ../src/backend.cpp ../src/cycle.cpp ../src/lightingservice.cpp ../src/inputlistener.cpp ../src/keycodes.cpp \
           ../src/keycodes_table.cpp ../src/macros.cpp ../src/razerdevice.cpp ../src/remapper.cpp \
           ../src/store.cpp ../src/theme.cpp ../src/translator.cpp
