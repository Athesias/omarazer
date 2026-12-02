#include "store.h"

#include "cycle.h"
#include "macros.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

namespace Store {

QString defaultPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/omarazer/config.json";
}

QJsonObject load(const QString &path, bool *found) {
    QFile file(path);
    if (found)
        *found = file.exists();
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

bool save(const QString &path, const QJsonObject &document) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(document).toJson());
    return file.commit();
}

QJsonObject defaultProfile() {
    QJsonArray stages;
    for (int dpi : {400, 800, 1600, 3200, 6400})
        stages.append(QJsonObject{{"x", dpi}, {"y", dpi}});
    QJsonArray leds;
    for (int i = 0; i < 13; ++i)
        leds.append("#44d17a");
    return QJsonObject{
        {"dpi", QJsonObject{{"stages", stages}, {"active", 2}, {"linked", true}}},
        {"pollRate", 1000},
        {"lighting", QJsonObject{
            {"mode", "spectrum"},
            {"color", "#44d17a"},
            {"zones", QJsonObject{{"wheel", "#44d17a"}, {"logo", "#44d17a"}, {"underglow", "#44d17a"}}},
            {"leds", leds},
            {"waveDirection", 1},
            // Spectrum and wave run on the mouse ("mouse", a fixed rainbow)
            // or with the user's own colors and speed ("custom").
            {"spectrum", QJsonObject{{"source", "mouse"}, {"colors", Cycle::rainbow()}, {"seconds", 8}}},
            {"wave", QJsonObject{{"source", "mouse"}, {"colors", Cycle::rainbow()}, {"seconds", 4}}},
            {"themeStyle", "accent"},
            {"vivid", true},
            {"brightness", 75},
            {"logoBrightness", 75},
            {"wheelBrightness", 75},
        }},
        {"scroll", QJsonObject{{"mode", 0}, {"acceleration", false}, {"smartReel", false}}},
        {"power", QJsonObject{{"idle", 300}, {"lowBattery", 10}}},
        {"buttons", QJsonObject{}},
        // Razer's Hypershift: hold "button" and the others do "buttons".
        {"hypershift", QJsonObject{{"button", ""}, {"buttons", QJsonObject{}}}},
        {"extraButtons", QJsonArray{}},
        // Put the mouse in driver mode, so the multi-function trigger, the
        // DPI button and the scroll-mode button can be remapped.
        {"takeOverButtons", false},
    };
}

static QJsonObject merged(const QJsonObject &defaults, const QJsonObject &value) {
    QJsonObject out = defaults;
    for (auto it = value.begin(); it != value.end(); ++it) {
        if (it.value().isObject() && defaults.value(it.key()).isObject() && it.key() != "buttons")
            out.insert(it.key(), merged(defaults.value(it.key()).toObject(), it.value().toObject()));
        else if (!defaults.contains(it.key()) || defaults.value(it.key()).type() == it.value().type()
                 || (defaults.value(it.key()).isDouble() && it.value().isDouble()))
            out.insert(it.key(), it.value());
    }
    return out;
}

QJsonObject normalized(const QJsonObject &profile, int maxDpi, int ledCount) {
    QJsonObject p = merged(defaultProfile(), profile);

    QJsonObject dpi = p.value("dpi").toObject();
    QJsonArray stages;
    for (const auto &s : dpi.value("stages").toArray()) {
        if (stages.size() >= 5)
            break;
        const QJsonObject stage = s.toObject();
        auto clamp = [maxDpi](int v) { return qBound(100, (v / 50) * 50, maxDpi); };
        stages.append(QJsonObject{{"x", clamp(stage.value("x").toInt(800))}, {"y", clamp(stage.value("y").toInt(800))}});
    }
    if (stages.isEmpty())
        stages = defaultProfile().value("dpi").toObject().value("stages").toArray();
    dpi.insert("stages", stages);
    dpi.insert("active", qBound(1, dpi.value("active").toInt(1), int(stages.size())));
    p.insert("dpi", dpi);

    const int rate = p.value("pollRate").toInt();
    p.insert("pollRate", rate == 125 || rate == 500 || rate == 1000 ? rate : 1000);

    QJsonObject lighting = p.value("lighting").toObject();
    QJsonArray leds = lighting.value("leds").toArray();
    while (leds.size() < ledCount)
        leds.append(lighting.value("color").toString("#44d17a"));
    while (leds.size() > ledCount)
        leds.removeLast();
    lighting.insert("leds", leds);
    for (const char *key : {"brightness", "logoBrightness", "wheelBrightness"})
        lighting.insert(key, qBound(0, lighting.value(key).toInt(75), 100));
    // "accent" was the first theme mode; it's now the theme mode's accent style.
    if (lighting.value("mode").toString() == "accent") {
        lighting.insert("mode", "theme");
        lighting.insert("themeStyle", "accent");
    }
    static const QStringList modes{"static", "spectrum", "wave", "zones", "custom", "theme", "off"};
    if (!modes.contains(lighting.value("mode").toString()))
        lighting.insert("mode", "spectrum");
    for (const char *mode : {"spectrum", "wave"}) {
        QJsonObject cycle = lighting.value(mode).toObject();
        if (cycle.value("source").toString() != "custom")
            cycle.insert("source", "mouse");
        QJsonArray colors;
        for (const auto &c : cycle.value("colors").toArray())
            if (colors.size() < 8 && QColor::isValidColorName(c.toString()) && c.toString().startsWith('#'))
                colors.append(QColor(c.toString()).name());
        cycle.insert("colors", colors.size() >= 2 ? colors : Cycle::rainbow());
        cycle.insert("seconds", qBound(0.5, cycle.value("seconds").toDouble(4), 60.0));
        lighting.insert(mode, cycle);
    }
    lighting.insert("waveDirection", lighting.value("waveDirection").toInt(1) == 2 ? 2 : 1);
    static const QStringList styles{"accent", "palette", "gradient"};
    if (!styles.contains(lighting.value("themeStyle").toString()))
        lighting.insert("themeStyle", "accent");
    p.insert("lighting", lighting);

    QJsonObject hypershift = p.value("hypershift").toObject();
    hypershift.insert("button", Macros::hypershiftButton(hypershift));
    // The mouse's own buttons only reach Linux in driver mode.
    if (!p.value("takeOverButtons").toBool() && Macros::onboardButtons().contains(hypershift.value("button").toString()))
        hypershift.insert("button", "");
    if (!hypershift.value("buttons").isObject())
        hypershift.insert("buttons", QJsonObject{});
    p.insert("hypershift", hypershift);

    QJsonObject power = p.value("power").toObject();
    power.insert("idle", qBound(60, power.value("idle").toInt(300), 900));
    power.insert("lowBattery", qBound(5, power.value("lowBattery").toInt(10), 25));
    p.insert("power", power);
    return p;
}

QStringList presetKeys(const QString &mode) {
    if (mode == "static")
        return {"color"};
    if (mode == "theme")
        return {"themeStyle", "vivid"};
    if (mode == "spectrum")
        return {"spectrum"};
    if (mode == "wave")
        return {"wave", "waveDirection"};
    if (mode == "zones")
        return {"zones"};
    if (mode == "custom")
        return {"leds"};
    return {};
}

QJsonArray builtinLightingPresets() {
    // Per-LED: logo, wheel, then the underglow left to right, blended along
    // a few stops.
    auto blend = [](const QString &name, const QString &logo, const QString &wheel, const QStringList &stops) {
        QJsonArray leds{logo, wheel};
        for (int i = 0; i < 11; ++i) {
            const double at = i / 10.0 * (stops.size() - 1);
            const int k = qMin(int(at), int(stops.size()) - 2);
            const QColor a(stops[k]), b(stops[k + 1]);
            const double t = at - k;
            leds.append(QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                                         a.blueF() + (b.blueF() - a.blueF()) * t).name());
        }
        return QJsonObject{{"id", "builtin:" + name.toLower().replace(' ', '-')}, {"name", name}, {"mode", "custom"},
                           {"builtin", true}, {"values", QJsonObject{{"leds", leds}}}};
    };
    QJsonArray rainbow;
    for (int i = 0; i < 13; ++i)
        rainbow.append(QColor::fromHsvF(i / 13.0, 1, 1).name());
    auto zones = [](const QString &name, const QString &wheel, const QString &logo, const QString &underglow) {
        return QJsonObject{{"id", "builtin:" + name.toLower().replace(' ', '-')}, {"name", name}, {"mode", "zones"},
                           {"builtin", true},
                           {"values", QJsonObject{{"zones", QJsonObject{{"wheel", wheel}, {"logo", logo}, {"underglow", underglow}}}}}};
    };
    auto cycle = [](const QString &name, const QString &mode, const QStringList &colors, double seconds) {
        return QJsonObject{{"id", "builtin:" + mode + "-" + name.toLower().replace(' ', '-')}, {"name", name}, {"mode", mode},
                           {"builtin", true},
                           {"values", QJsonObject{{mode, QJsonObject{{"source", "custom"}, {"colors", QJsonArray::fromStringList(colors)},
                                                                     {"seconds", seconds}}}}}};
    };
    auto onTheMouse = [](const QString &mode) {
        QJsonObject values{{mode, QJsonObject{{"source", "mouse"}, {"colors", Cycle::rainbow()}, {"seconds", mode == "wave" ? 4 : 8}}}};
        if (mode == "wave")
            values.insert("waveDirection", 1);
        return QJsonObject{{"id", "builtin:" + mode + "-mouse"}, {"name", "Rainbow on the mouse"}, {"mode", mode},
                           {"builtin", true}, {"values", values}};
    };
    QJsonArray cycles;
    for (const QString mode : {"spectrum", "wave"}) {
        const double pace = mode == "wave" ? 0.5 : 1.0;
        cycles.append(onTheMouse(mode));
        cycles.append(cycle("Ocean", mode, {"#00e5ff", "#2a6bff", "#8a3ffc", "#2a6bff"}, 10 * pace));
        cycles.append(cycle("Fire", mode, {"#ff0000", "#ff5a00", "#ffb000", "#ff5a00"}, 3 * pace));
        cycles.append(cycle("Synthwave", mode, {"#ff3fb4", "#8a3ffc", "#00e5ff"}, 6 * pace));
        cycles.append(cycle("Forest", mode, {"#00ff40", "#a0ff00", "#00c060", "#00ffa0"}, 12 * pace));
        cycles.append(cycle("Siren", mode, {"#ff0000", "#ff0000", "#0000ff", "#0000ff"}, 1 * pace));
    }
    QJsonArray all{
        QJsonObject{{"id", "builtin:rainbow"}, {"name", "Rainbow"}, {"mode", "custom"}, {"builtin", true},
                    {"values", QJsonObject{{"leds", rainbow}}}},
        blend("Sunset", "#ff2a6d", "#ffd60a", {"#ff2a6d", "#ff7a00", "#ffd60a"}),
        blend("Ocean", "#00e5ff", "#2a6bff", {"#00e5ff", "#2a6bff", "#8a3ffc"}),
        blend("Fire", "#ff2a00", "#ffd60a", {"#ff0000", "#ff5a00", "#ffb000", "#ff5a00", "#ff0000"}),
        blend("Aurora", "#8a3ffc", "#00ff9c", {"#00ff9c", "#00e5ff", "#8a3ffc", "#ff3fb4"}),
        blend("Two-tone", "#ffffff", "#ffffff", {"#ff3fb4", "#ff3fb4", "#00e5ff", "#00e5ff"}),
        zones("Ice", "#ffffff", "#00e5ff", "#2a6bff"),
        zones("Ember", "#ffd60a", "#ff7a00", "#ff2a00"),
        zones("Neon", "#00ff9c", "#ff3fb4", "#8a3ffc"),
    };
    for (const auto &c : cycles)
        all.append(c);
    return all;
}

QJsonValue get(const QJsonObject &object, const QString &path) {
    const QStringList keys = path.split('.');
    QJsonValue value = object;
    for (const auto &key : keys)
        value = value.toObject().value(key);
    return value;
}

QJsonObject set(const QJsonObject &object, const QString &path, const QJsonValue &value) {
    const QString head = path.section('.', 0, 0);
    const QString rest = path.section('.', 1);
    QJsonObject out = object;
    out.insert(head, rest.isEmpty() ? value : QJsonValue(set(object.value(head).toObject(), rest, value)));
    return out;
}

}
