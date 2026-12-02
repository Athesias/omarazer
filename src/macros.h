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
// The input a key code from the mouse stands for: "BTN_SIDE", or
// "DPI_BUTTON" for a button with no Linux name.
QString inputFor(int code);

// The multi-function trigger, the DPI button and the scroll-mode button.
// The mouse handles them itself unless it's in driver mode, where it sends
// them to Linux as BTN_TASK and two unnamed buttons instead.
const QStringList &onboardButtons();

// The whole preset: one mapping per bound input, plus mappings that silence
// the high resolution wheel events of a remapped wheel direction.
//
// hypershift is {"button": input, "buttons": {input: binding}}, Razer's
// Hypershift: while the button is held, the other buttons do their
// Hypershift binding instead. The Hypershift button itself does nothing
// else, and a button without a Hypershift binding keeps its usual one.
QJsonArray preset(const QJsonObject &bindings, const QJsonArray &macros, const QJsonObject &hypershift = {});
// The button that works as Hypershift, or empty when none does.
QString hypershiftButton(const QJsonObject &hypershift);

// A short human description of a binding: "Ctrl + C", "Macro: Build".
QString describe(const QJsonObject &binding, const QJsonArray &macros);

}
