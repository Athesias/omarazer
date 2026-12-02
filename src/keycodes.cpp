#include "keycodes.h"

#include <QHash>

namespace KeyCodes {

QString name(int code) {
    static const QHash<int, QString> byCode = [] {
        QHash<int, QString> map;
        for (const auto &k : all())
            map.insert(k.code, k.name);
        return map;
    }();
    return byCode.value(code);
}

int code(const QString &name) {
    static const QHash<QString, int> byName = [] {
        QHash<QString, int> map;
        for (const auto &k : all())
            map.insert(k.name, k.code);
        return map;
    }();
    return byName.value(name, -1);
}

QString label(const QString &name) {
    static const QHash<QString, QString> special{
        {"KEY_LEFTCTRL", "Left Ctrl"},   {"KEY_RIGHTCTRL", "Right Ctrl"},
        {"KEY_LEFTSHIFT", "Left Shift"}, {"KEY_RIGHTSHIFT", "Right Shift"},
        {"KEY_LEFTALT", "Left Alt"},     {"KEY_RIGHTALT", "Right Alt"},
        {"KEY_LEFTMETA", "Super"},       {"KEY_RIGHTMETA", "Right Super"},
        {"KEY_ESC", "Esc"},              {"KEY_BACKSPACE", "Backspace"},
        {"KEY_PAGEUP", "Page Up"},       {"KEY_PAGEDOWN", "Page Down"},
        {"KEY_VOLUMEUP", "Volume Up"},   {"KEY_VOLUMEDOWN", "Volume Down"},
        {"KEY_PLAYPAUSE", "Play/Pause"}, {"KEY_NEXTSONG", "Next Track"},
        {"KEY_PREVIOUSSONG", "Previous Track"}, {"KEY_MUTE", "Mute"},
        {"KEY_SYSRQ", "Print"},          {"KEY_CAPSLOCK", "Caps Lock"},
        {"KEY_GRAVE", "`"},  {"KEY_MINUS", "-"},  {"KEY_EQUAL", "="},
        {"KEY_LEFTBRACE", "["}, {"KEY_RIGHTBRACE", "]"}, {"KEY_BACKSLASH", "\\"},
        {"KEY_SEMICOLON", ";"}, {"KEY_APOSTROPHE", "'"}, {"KEY_COMMA", ","},
        {"KEY_DOT", "."}, {"KEY_SLASH", "/"},
        {"BTN_LEFT", "Left Click"},      {"BTN_RIGHT", "Right Click"},
        {"BTN_MIDDLE", "Middle Click"},  {"BTN_SIDE", "Back"},
        {"BTN_EXTRA", "Forward"},        {"BTN_FORWARD", "Button 6"},
        {"BTN_BACK", "Button 7"},        {"BTN_TASK", "Button 8"},
    };
    if (special.contains(name))
        return special.value(name);
    QString text = name;
    if (text.startsWith("KEY_") || text.startsWith("BTN_"))
        text = text.mid(4);
    if (text.size() <= 1)
        return text;
    // Title case the rest: KEY_HOME reads "Home", KEY_F12 stays "F12".
    QString out;
    bool start = true;
    for (QChar c : text) {
        if (c == '_') { out += ' '; start = true; continue; }
        out += start ? c.toUpper() : c.toLower();
        start = false;
    }
    return out;
}

bool forCharacter(QChar c, QString *key, bool *shift) {
    static const QString plain = "`1234567890-=qwertyuiop[]\\asdfghjkl;'zxcvbnm,./ ";
    static const QString shifted = "~!@#$%^&*()_+QWERTYUIOP{}|ASDFGHJKL:\"ZXCVBNM<>? ";
    static const QStringList keys{
        "KEY_GRAVE", "KEY_1", "KEY_2", "KEY_3", "KEY_4", "KEY_5", "KEY_6", "KEY_7", "KEY_8", "KEY_9", "KEY_0",
        "KEY_MINUS", "KEY_EQUAL", "KEY_Q", "KEY_W", "KEY_E", "KEY_R", "KEY_T", "KEY_Y", "KEY_U", "KEY_I",
        "KEY_O", "KEY_P", "KEY_LEFTBRACE", "KEY_RIGHTBRACE", "KEY_BACKSLASH", "KEY_A", "KEY_S", "KEY_D",
        "KEY_F", "KEY_G", "KEY_H", "KEY_J", "KEY_K", "KEY_L", "KEY_SEMICOLON", "KEY_APOSTROPHE", "KEY_Z",
        "KEY_X", "KEY_C", "KEY_V", "KEY_B", "KEY_N", "KEY_M", "KEY_COMMA", "KEY_DOT", "KEY_SLASH", "KEY_SPACE"};
    if (c == '\n') { *key = "KEY_ENTER"; *shift = false; return true; }
    if (c == '\t') { *key = "KEY_TAB"; *shift = false; return true; }
    int i = plain.indexOf(c);
    if (i >= 0) { *key = keys[i]; *shift = false; return true; }
    i = shifted.indexOf(c);
    if (i >= 0) { *key = keys[i]; *shift = c != ' '; return true; }
    return false;
}

}
