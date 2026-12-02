#pragma once

#include <QList>
#include <QString>

struct KeyCode {
    int code;
    QString name;
};

// Names for Linux key and button codes, shared by the macro recorder, the
// button editor and the input-remapper preset writer.
namespace KeyCodes {
const QList<KeyCode> &all();
QString name(int code);
int code(const QString &name);
// "KEY_LEFTCTRL" reads as "Left Ctrl", "BTN_SIDE" as "Back".
QString label(const QString &name);
// The key a printable ASCII character is typed with on a US layout, and
// whether it needs Shift. Returns false for characters with no such key.
bool forCharacter(QChar c, QString *key, bool *shift);
}
