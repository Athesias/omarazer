#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Turns OmaRazer's macros and button bindings into input-remapper 2 presets.
//
// A macro is {"id", "name", "mode": once|repeat|hold|toggle, "repeat": n,
// "steps": [...]}, where a step is one of
//   {"type": "tap"|"down"|"up", "key": "KEY_A"}   (keys and BTN_ buttons)
//   {"type": "wait", "ms": 50}
//   {"type": "text", "text": "hello"}
//   {"type": "wheel", "direction": "up"|"down"|"left"|"right", "amount": 1}
//
// A binding is {"action": "default"|"disabled"|"keys"|"macro"|"text"|"scroll",
// "keys": ["KEY_LEFTCTRL", "KEY_C"], "macro": id, "text": "...",
// "direction": "up"}.
namespace Macros {

// The input-remapper macro language for a macro: key(KEY_A).wait(50)...
QString script(const QJsonObject &macro);
QString textScript(const QString &text, QStringList *unsupported = nullptr);
QString wheelScript(const QString &direction, int amount);

// input-remapper's output_symbol for a binding, or empty for "default".
QString outputSymbol(const QJsonObject &binding, const QJsonArray &macros);

// "keyboard", "mouse" or "keyboard + mouse", whichever the output needs.
QString targetFor(const QString &symbol);

// The mouse inputs a binding can sit on. Wheel and tilt directions are
// relative axes, which input-remapper treats as buttons past a threshold.
struct Input {
    QString id;
    int type;
    int code;
    int threshold;      // 0 for buttons
    int hiResCode;      // the high resolution twin of a wheel axis, or -1
};
Input input(const QString &id);

// The whole preset: one mapping per bound input, plus mappings that silence
// the high resolution wheel events of a remapped wheel direction.
QJsonArray preset(const QJsonObject &bindings, const QJsonArray &macros);

// A short human description of a binding: "Ctrl + C", "Macro: Build".
QString describe(const QJsonObject &binding, const QJsonArray &macros);

}
