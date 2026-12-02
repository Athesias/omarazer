#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>
#include <QString>

// OmaRazer's settings: named profiles of everything the mouse does, plus the
// macros they share, in one JSON document at ~/.config/omarazer/config.json.
//
// {"version": 1, "activeProfile": "Default", "profileOrder": [...],
//  "profiles": {"Default": {dpi, pollRate, lighting, scroll, power, buttons}},
//  "macros": [...], "lightingPresets": [{id, name, mode, values}]}
namespace Store {
QString defaultPath();
QJsonObject load(const QString &path, bool *found = nullptr);
// Writes beside the file and renames over it, so a crash never leaves half
// a config behind.
bool save(const QString &path, const QJsonObject &document);

QJsonObject defaultProfile();
// Fills in anything a profile is missing (older versions, hand edits) and
// clamps values to what the mouse accepts.
QJsonObject normalized(const QJsonObject &profile, int maxDpi = 35000, int ledCount = 13);

// The lighting settings a preset of an effect keeps ("leds" for per-LED,
// "zones" for zones, ...). Empty for effects that have nothing to choose.
QStringList presetKeys(const QString &mode);
// Ready-made presets that come with OmaRazer, read-only.
QJsonArray builtinLightingPresets();

// Reads and writes "lighting.mode"-style paths inside a JSON object.
QJsonValue get(const QJsonObject &object, const QString &path);
QJsonObject set(const QJsonObject &object, const QString &path, const QJsonValue &value);
}
