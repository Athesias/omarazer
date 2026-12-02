#include "store.h"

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
            {"brightness", 75},
            {"logoBrightness", 75},
            {"wheelBrightness", 75},
        }},
        {"scroll", QJsonObject{{"mode", 0}, {"acceleration", false}, {"smartReel", false}}},
        {"power", QJsonObject{{"idle", 300}, {"lowBattery", 10}}},
        {"buttons", QJsonObject{}},
        {"extraButtons", QJsonArray{}},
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
    static const QStringList modes{"static", "spectrum", "wave", "zones", "custom", "accent", "off"};
    if (!modes.contains(lighting.value("mode").toString()))
        lighting.insert("mode", "spectrum");
    p.insert("lighting", lighting);

    QJsonObject power = p.value("power").toObject();
    power.insert("idle", qBound(60, power.value("idle").toInt(300), 900));
    power.insert("lowBattery", qBound(5, power.value("lowBattery").toInt(10), 25));
    p.insert("power", power);
    return p;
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
