#include "macros.h"

#include "keycodes.h"

#include <QCoreApplication>

namespace Macros {

static QString tr(const char *text) { return QCoreApplication::translate("Macros", text); }

QString wheelScript(const QString &direction, int amount) {
    // Send both resolutions: libinput reads the high resolution axis when a
    // device has one and the classic one otherwise.
    const bool vertical = direction == "up" || direction == "down";
    const int sign = (direction == "up" || direction == "right") ? 1 : -1;
    const QString axis = vertical ? "REL_WHEEL" : "REL_HWHEEL";
    QStringList parts;
    for (int i = 0; i < qMax(1, amount); ++i)
        parts << QString("event(EV_REL, %1, %2).event(EV_REL, %1_HI_RES, %3)").arg(axis).arg(sign).arg(sign * 120);
    return parts.join('.');
}

QString textScript(const QString &text, QStringList *unsupported) {
    QStringList parts;
    for (QChar c : text) {
        QString key;
        bool shift = false;
        if (!KeyCodes::forCharacter(c, &key, &shift)) {
            if (unsupported)
                unsupported->append(QString(c));
            continue;
        }
        parts << (shift ? QString("modify(KEY_LEFTSHIFT, key(%1))").arg(key) : QString("key(%1)").arg(key));
    }
    return parts.join('.');
}

QString script(const QJsonObject &macro) {
    QStringList parts;
    for (const auto &value : macro.value("steps").toArray()) {
        const QJsonObject step = value.toObject();
        const QString type = step.value("type").toString();
        const QString key = step.value("key").toString();
        if ((type == "tap" || type == "down" || type == "up") && KeyCodes::code(key) < 0)
            continue;
        if (type == "tap")
            parts << QString("key(%1)").arg(key);
        else if (type == "down")
            parts << QString("key_down(%1)").arg(key);
        else if (type == "up")
            parts << QString("key_up(%1)").arg(key);
        else if (type == "wait" && step.value("ms").toInt() > 0)
            parts << QString("wait(%1)").arg(step.value("ms").toInt());
        else if (type == "text") {
            const QString text = textScript(step.value("text").toString());
            if (!text.isEmpty())
                parts << text;
        } else if (type == "wheel")
            parts << wheelScript(step.value("direction").toString(), step.value("amount").toInt(1));
    }
    const QString body = parts.join('.');
    if (body.isEmpty())
        return {};

    const QString mode = macro.value("mode").toString("once");
    if (mode == "repeat")
        return QString("repeat(%1, %2)").arg(qBound(1, macro.value("repeat").toInt(2), 999)).arg(body);
    if (mode == "hold")
        return QString("hold(%1)").arg(body);
    if (mode == "toggle")
        return QString("toggle(%1)").arg(body);
    // A single key(...) is still a macro to input-remapper, so it runs once
    // per press like every other macro.
    return body;
}

static QJsonObject findMacro(const QJsonArray &macros, const QString &id) {
    for (const auto &m : macros)
        if (m.toObject().value("id").toString() == id)
            return m.toObject();
    return {};
}

QString outputSymbol(const QJsonObject &binding, const QJsonArray &macros) {
    const QString action = binding.value("action").toString("default");
    if (action == "disabled")
        return "disable";
    if (action == "keys" || action == "mouse") {
        QStringList keys;
        for (const auto &k : binding.value("keys").toArray())
            if (KeyCodes::code(k.toString()) >= 0)
                keys << k.toString();
        // "a + b" is input-remapper's own syntax for holding a combination
        // for as long as the button is held.
        return keys.join(" + ");
    }
    if (action == "macro")
        return script(findMacro(macros, binding.value("macro").toString()));
    if (action == "text")
        return textScript(binding.value("text").toString());
    if (action == "scroll")
        return wheelScript(binding.value("direction").toString("up"), binding.value("amount").toInt(1));
    return {};
}

QString targetFor(const QString &symbol) {
    const bool keys = symbol.contains("KEY_");
    const bool mouse = symbol.contains("BTN_") || symbol.contains("EV_REL");
    if (keys && mouse)
        return "keyboard + mouse";
    return mouse ? "mouse" : "keyboard";
}

Input input(const QString &id) {
    // Linux input constants: EV_KEY 1, EV_REL 2; REL_HWHEEL 6, REL_WHEEL 8,
    // REL_WHEEL_HI_RES 11, REL_HWHEEL_HI_RES 12.
    if (id == "WHEEL_UP") return {id, 2, 8, 1, 11};
    if (id == "WHEEL_DOWN") return {id, 2, 8, -1, 11};
    if (id == "TILT_LEFT") return {id, 2, 6, -1, 12};
    if (id == "TILT_RIGHT") return {id, 2, 6, 1, 12};
    return {id, 1, KeyCodes::code(id), 0, -1};
}

static QJsonObject combination(int type, int code, int threshold) {
    QJsonObject config{{"type", type}, {"code", code}};
    if (threshold != 0)
        config.insert("analog_threshold", threshold);
    return config;
}

QJsonArray preset(const QJsonObject &bindings, const QJsonArray &macros) {
    QJsonArray mappings;
    const QStringList ids = bindings.keys();
    for (const auto &id : ids) {
        const QString symbol = outputSymbol(bindings.value(id).toObject(), macros);
        const Input in = input(id);
        // Left click always stays a left click, so a binding can never take
        // away the way to undo it.
        if (symbol.isEmpty() || in.code < 0 || id == "BTN_LEFT")
            continue;
        mappings.append(QJsonObject{
            {"input_combination", QJsonArray{combination(in.type, in.code, in.threshold)}},
            {"target_uinput", targetFor(symbol)},
            {"output_symbol", symbol},
            {"mapping_type", "key_macro"},
            {"name", "OmaRazer " + id},
        });
        if (in.hiResCode >= 0)
            mappings.append(QJsonObject{
                {"input_combination", QJsonArray{combination(in.type, in.hiResCode, in.threshold)}},
                {"target_uinput", "mouse"},
                {"output_symbol", "disable"},
                {"mapping_type", "key_macro"},
                {"name", "OmaRazer " + id + " (high resolution)"},
            });
    }
    return mappings;
}

QString describe(const QJsonObject &binding, const QJsonArray &macros) {
    const QString action = binding.value("action").toString("default");
    if (action == "disabled")
        return tr("Disabled");
    if (action == "keys" || action == "mouse") {
        QStringList labels;
        for (const auto &k : binding.value("keys").toArray())
            labels << KeyCodes::label(k.toString());
        return labels.isEmpty() ? tr("Default") : labels.join(" + ");
    }
    if (action == "macro") {
        const QJsonObject macro = findMacro(macros, binding.value("macro").toString());
        return macro.isEmpty() ? tr("Missing macro") : tr("Macro: %1").arg(macro.value("name").toString());
    }
    if (action == "text")
        return tr("Type: %1").arg(binding.value("text").toString());
    if (action == "scroll") {
        const QString d = binding.value("direction").toString("up");
        return d == "up" ? tr("Scroll up") : d == "down" ? tr("Scroll down") : d == "left" ? tr("Scroll left") : tr("Scroll right");
    }
    return tr("Default");
}

}
