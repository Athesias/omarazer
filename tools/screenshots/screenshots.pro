# Renders the documentation screenshots; see tools/screenshots/take.sh.
QT += core gui qml quick quickcontrols2 dbus svg
CONFIG += c++17
TARGET = screenshots
P = $$PWD/../../src
INCLUDEPATH += $$P
HEADERS += $$P/backend.h $$P/cycle.h $$P/lightingservice.h $$P/inputlistener.h $$P/keycodes.h $$P/macros.h \
           $$P/razerdevice.h $$P/remapper.h $$P/store.h $$P/theme.h $$P/translator.h
SOURCES += screenshots.cpp $$P/backend.cpp $$P/cycle.cpp $$P/lightingservice.cpp $$P/inputlistener.cpp $$P/keycodes.cpp \
           $$P/keycodes_table.cpp $$P/macros.cpp $$P/razerdevice.cpp $$P/remapper.cpp $$P/store.cpp $$P/theme.cpp \
           $$P/translator.cpp
RESOURCES += $$P/resources.qrc
