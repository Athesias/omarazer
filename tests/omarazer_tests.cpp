#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "alert.h"
#include "backend.h"
#include "cycle.h"
#include "keycodes.h"
#include "macros.h"
#include "remapper.h"
#include "store.h"
#include "theme.h"
#include "translator.h"

class OmarazerTests : public QObject {
    Q_OBJECT

private slots:
    // Key names

    void keyNamesRoundTrip()
    {
        QCOMPARE(KeyCodes::name(30), QString("KEY_A"));
        QCOMPARE(KeyCodes::code("BTN_SIDE"), 0x113);
        // BTN_LEFT shares its code with the BTN_MOUSE range marker.
        QCOMPARE(KeyCodes::name(0x110), QString("BTN_LEFT"));
        QCOMPARE(KeyCodes::code("BTN_LEFT"), 0x110);
        QCOMPARE(KeyCodes::code("NOT_A_KEY"), -1);
        QCOMPARE(KeyCodes::label("KEY_LEFTCTRL"), QString("Left Ctrl"));
        QCOMPARE(KeyCodes::label("KEY_F12"), QString("F12"));
        QCOMPARE(KeyCodes::label("KEY_HOME"), QString("Home"));
    }

    void charactersMapToUsKeys()
    {
        QString key;
        bool shift = true;
        QVERIFY(KeyCodes::forCharacter('a', &key, &shift));
        QCOMPARE(key, QString("KEY_A"));
        QVERIFY(!shift);
        QVERIFY(KeyCodes::forCharacter('!', &key, &shift));
        QCOMPARE(key, QString("KEY_1"));
        QVERIFY(shift);
        QVERIFY(!KeyCodes::forCharacter(QChar(0x00e9), &key, &shift));
    }

    // Macros and presets

    void macroScriptChainsSteps()
    {
        const QJsonObject macro{
            {"mode", "once"},
            {"steps", QJsonArray{
                QJsonObject{{"type", "down"}, {"key", "KEY_LEFTSHIFT"}},
                QJsonObject{{"type", "wait"}, {"ms", 40}},
                QJsonObject{{"type", "tap"}, {"key", "KEY_SPACE"}},
                QJsonObject{{"type", "up"}, {"key", "KEY_LEFTSHIFT"}},
                QJsonObject{{"type", "tap"}, {"key", "NOT_A_KEY"}},
            }},
        };
        QCOMPARE(Macros::script(macro),
                 QString("key_down(KEY_LEFTSHIFT).wait(40).key(KEY_SPACE).key_up(KEY_LEFTSHIFT)"));
    }

    void macroModesWrapTheBody()
    {
        QJsonObject macro{{"steps", QJsonArray{QJsonObject{{"type", "tap"}, {"key", "KEY_A"}}}}};
        macro.insert("mode", "repeat");
        macro.insert("repeat", 3);
        QCOMPARE(Macros::script(macro), QString("repeat(3, key(KEY_A))"));
        macro.insert("mode", "hold");
        QCOMPARE(Macros::script(macro), QString("hold(key(KEY_A))"));
        macro.insert("mode", "toggle");
        QCOMPARE(Macros::script(macro), QString("toggle(key(KEY_A))"));
        QCOMPARE(Macros::script(QJsonObject{{"steps", QJsonArray{}}}), QString());
    }

    void textTypesWithShift()
    {
        QStringList unsupported;
        QCOMPARE(Macros::textScript("Hi!", &unsupported),
                 QString("modify(KEY_LEFTSHIFT, key(KEY_H)).key(KEY_I).modify(KEY_LEFTSHIFT, key(KEY_1))"));
        QVERIFY(unsupported.isEmpty());
        Macros::textScript(QString("a") + QChar(0x00e9), &unsupported);
        QCOMPARE(unsupported, QStringList{QString(QChar(0x00e9))});
    }

    void wheelSendsBothResolutions()
    {
        QCOMPARE(Macros::wheelScript("down", 1),
                 QString("event(EV_REL, REL_WHEEL, -1).event(EV_REL, REL_WHEEL_HI_RES, -120)"));
        QCOMPARE(Macros::wheelScript("right", 2).count("REL_HWHEEL,"), 2);
    }

    void bindingsBecomeOutputSymbols()
    {
        const QJsonArray macros{QJsonObject{{"id", "m1"}, {"name", "Jump"},
                                            {"steps", QJsonArray{QJsonObject{{"type", "tap"}, {"key", "KEY_SPACE"}}}}}};
        QCOMPARE(Macros::outputSymbol(QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_LEFTCTRL", "KEY_C"}}}, macros),
                 QString("KEY_LEFTCTRL + KEY_C"));
        QCOMPARE(Macros::outputSymbol(QJsonObject{{"action", "mouse"}, {"keys", QJsonArray{"BTN_MIDDLE"}}}, macros),
                 QString("BTN_MIDDLE"));
        QCOMPARE(Macros::outputSymbol(QJsonObject{{"action", "disabled"}}, macros), QString("disable"));
        QCOMPARE(Macros::outputSymbol(QJsonObject{{"action", "macro"}, {"macro", "m1"}}, macros), QString("key(KEY_SPACE)"));
        QCOMPARE(Macros::outputSymbol(QJsonObject{{"action", "macro"}, {"macro", "gone"}}, macros), QString());
        QCOMPARE(Macros::outputSymbol(QJsonObject{{"action", "default"}}, macros), QString());
        QCOMPARE(Macros::describe(QJsonObject{{"action", "macro"}, {"macro", "m1"}}, macros), QString("Macro: Jump"));
        QCOMPARE(Macros::describe(QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_LEFTCTRL", "KEY_C"}}}, macros),
                 QString("Left Ctrl + C"));
    }

    void targetsMatchTheOutput()
    {
        QCOMPARE(Macros::targetFor("KEY_A"), QString("keyboard"));
        QCOMPARE(Macros::targetFor("BTN_LEFT"), QString("mouse"));
        QCOMPARE(Macros::targetFor("key(KEY_A).key(BTN_LEFT)"), QString("keyboard + mouse"));
        QCOMPARE(Macros::targetFor(Macros::wheelScript("up", 1)), QString("mouse"));
    }

    void presetSkipsLeftClickAndSilencesHighResWheel()
    {
        const QJsonObject bindings{
            {"BTN_LEFT", QJsonObject{{"action", "disabled"}}},
            {"BTN_SIDE", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_A"}}}},
            {"WHEEL_UP", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_VOLUMEUP"}}}},
            {"TILT_LEFT", QJsonObject{{"action", "default"}}},
        };
        const QJsonArray preset = Macros::preset(bindings, {});
        QCOMPARE(preset.size(), 3);
        QStringList inputs;
        for (const auto &m : preset) {
            const QJsonObject input = m.toObject().value("input_combination").toArray().first().toObject();
            inputs << QString("%1:%2:%3").arg(input.value("type").toInt()).arg(input.value("code").toInt())
                          .arg(input.value("analog_threshold").toInt());
            QCOMPARE(m.toObject().value("mapping_type").toString(), QString("key_macro"));
        }
        QVERIFY(inputs.contains("1:275:0"));      // BTN_SIDE
        QVERIFY(inputs.contains("2:8:1"));        // REL_WHEEL up
        QVERIFY(inputs.contains("2:11:1"));       // REL_WHEEL_HI_RES up, silenced
    }

    void hypershiftBecomesCombinations()
    {
        const QJsonObject bindings{
            {"BTN_RIGHT", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_A"}}}},
            {"BTN_SIDE", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_B"}}}},
        };
        const QJsonObject hypershift{
            {"button", "BTN_SIDE"},
            {"buttons", QJsonObject{
                {"BTN_RIGHT", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_LEFTCTRL", "KEY_C"}}}},
                {"BTN_LEFT", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_ENTER"}}}},
                {"WHEEL_UP", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_VOLUMEUP"}}}},
            }},
        };
        const QJsonArray preset = Macros::preset(bindings, {}, hypershift);
        QHash<QString, QJsonObject> byName;
        for (const auto &m : preset)
            byName.insert(m.toObject().value("name").toString(), m.toObject());

        // The Hypershift button only shifts: its own binding is set aside.
        QVERIFY(!byName.contains("OmaRazer BTN_SIDE"));
        QCOMPARE(byName.value("OmaRazer Hypershift").value("output_symbol").toString(), QString("disable"));
        // The normal binding stays, and Hypershift + right is a combination
        // that starts with the Hypershift button.
        QCOMPARE(byName.value("OmaRazer BTN_RIGHT").value("output_symbol").toString(), QString("KEY_A"));
        const QJsonObject combo = byName.value("OmaRazer Hypershift + BTN_RIGHT");
        QCOMPARE(combo.value("output_symbol").toString(), QString("KEY_LEFTCTRL + KEY_C"));
        const QJsonArray inputs = combo.value("input_combination").toArray();
        QCOMPARE(inputs.size(), 2);
        QCOMPARE(inputs[0].toObject().value("code").toInt(), KeyCodes::code("BTN_SIDE"));
        QCOMPARE(inputs[1].toObject().value("code").toInt(), KeyCodes::code("BTN_RIGHT"));
        QCOMPARE(combo.value("release_combination_keys").toBool(true), false);
        // Left click can have a Hypershift action, since plain left click stays.
        QVERIFY(byName.contains("OmaRazer Hypershift + BTN_LEFT"));
        QVERIFY(!byName.contains("OmaRazer BTN_LEFT"));
        // The wheel silences its high resolution twin only while shifted.
        QVERIFY(byName.contains("OmaRazer Hypershift + WHEEL_UP (high resolution)"));
        QVERIFY(!byName.contains("OmaRazer WHEEL_UP (high resolution)"));

        // A wheel direction or left click can't be the Hypershift button.
        QVERIFY(Macros::hypershiftButton(QJsonObject{{"button", "WHEEL_UP"}}).isEmpty());
        QVERIFY(Macros::hypershiftButton(QJsonObject{{"button", "BTN_LEFT"}}).isEmpty());
        QCOMPARE(Macros::preset(bindings, {}, QJsonObject{{"button", "BTN_LEFT"}}).size(), 2);
    }

    void mouseButtonsCanBeTakenOver()
    {
        // What the mouse sends in driver mode, as recorded on the real mouse.
        QCOMPARE(Macros::input("MULTI_TRIGGER").code, 0x117);
        QCOMPARE(Macros::input("DPI_BUTTON").code, 0x11b);
        QCOMPARE(Macros::input("SCROLL_MODE_BUTTON").code, 0x11c);
        QCOMPARE(Macros::inputFor(0x117), QString("MULTI_TRIGGER"));
        QCOMPARE(Macros::inputFor(0x11b), QString("DPI_BUTTON"));
        QCOMPARE(Macros::inputFor(0x113), QString("BTN_SIDE"));

        // The trigger works as Hypershift only while OmaRazer handles it.
        QJsonObject profile{{"hypershift", QJsonObject{{"button", "MULTI_TRIGGER"}}}};
        QCOMPARE(Store::normalized(profile, 35000, 13).value("hypershift").toObject().value("button").toString(), QString());
        profile.insert("takeOverButtons", true);
        QCOMPARE(Store::normalized(profile, 35000, 13).value("hypershift").toObject().value("button").toString(),
                 QString("MULTI_TRIGGER"));
        const QJsonArray preset = Macros::preset(
            QJsonObject{{"DPI_BUTTON", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_F13"}}}}}, {},
            QJsonObject{{"button", "MULTI_TRIGGER"},
                        {"buttons", QJsonObject{{"BTN_RIGHT", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_A"}}}}}}});
        bool dpi = false, combo = false;
        for (const auto &m : preset) {
            const QJsonArray inputs = m.toObject().value("input_combination").toArray();
            if (inputs.size() == 1 && inputs[0].toObject().value("code").toInt() == 0x11b)
                dpi = m.toObject().value("output_symbol").toString() == "KEY_F13";
            if (inputs.size() == 2 && inputs[0].toObject().value("code").toInt() == 0x117)
                combo = true;
        }
        QVERIFY(dpi);
        QVERIFY(combo);

        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        auto find = [&](const QString &id) {
            for (const auto &b : backend.buttons())
                if (b.toMap().value("id") == id)
                    return b.toMap();
            return QVariantMap();
        };
        QVERIFY(find("DPI_BUTTON").value("inMouse").toBool());
        QVERIFY(!find("MULTI_TRIGGER").value("holdable").toBool());
        backend.setTakeOverButtons(true);
        QVERIFY(!find("DPI_BUTTON").value("inMouse").toBool());
        QVERIFY(find("MULTI_TRIGGER").value("holdable").toBool());
        backend.setBinding("DPI_BUTTON", QVariantMap{{"action", "keys"}, {"keys", QStringList{"KEY_F13"}}});
        QVERIFY(Store::get(backend.profileJson(), "extraButtons").toArray().isEmpty());
    }

    void backendKeepsHypershiftBindings()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        backend.setHypershiftButton("BTN_EXTRA");
        backend.setBinding("BTN_RIGHT", QVariantMap{{"action", "keys"}, {"keys", QStringList{"KEY_F5"}}}, true);
        QCOMPARE(Store::get(backend.profileJson(), "hypershift.button").toString(), QString("BTN_EXTRA"));
        QCOMPARE(Store::get(backend.profileJson(), "hypershift.buttons.BTN_RIGHT.keys").toArray().first().toString(),
                 QString("KEY_F5"));
        QVERIFY(Store::get(backend.profileJson(), "buttons.BTN_RIGHT").isUndefined());
        for (const auto &b : backend.buttons()) {
            const QVariantMap m = b.toMap();
            if (m.value("id") == "BTN_EXTRA")
                QVERIFY(m.value("isHypershift").toBool());
            if (m.value("id") == "BTN_RIGHT")
                QVERIFY(m.value("hypershiftCustomized").toBool());
        }
        backend.undo();
        QVERIFY(Store::get(backend.profileJson(), "hypershift.buttons.BTN_RIGHT").isUndefined());
        backend.setHypershiftButton("");
        QCOMPARE(Store::get(backend.profileJson(), "hypershift.button").toString(), QString());
    }

    // Store

    void storeNormalizesProfiles()
    {
        const QJsonObject bad{
            {"dpi", QJsonObject{{"stages", QJsonArray{QJsonObject{{"x", 50}, {"y", 99999}}}}, {"active", 7}}},
            {"pollRate", 333},
            {"lighting", QJsonObject{{"mode", "disco"}, {"brightness", 140}, {"leds", QJsonArray{"#ff0000"}}}},
            {"power", QJsonObject{{"idle", 5}, {"lowBattery", 90}}},
        };
        const QJsonObject p = Store::normalized(bad, 35000, 13);
        const QJsonObject stage = p.value("dpi").toObject().value("stages").toArray().first().toObject();
        QCOMPARE(stage.value("x").toInt(), 100);
        QCOMPARE(stage.value("y").toInt(), 35000);
        QCOMPARE(p.value("dpi").toObject().value("active").toInt(), 1);
        QCOMPARE(p.value("pollRate").toInt(), 1000);
        QCOMPARE(p.value("lighting").toObject().value("mode").toString(), QString("spectrum"));
        QCOMPARE(p.value("lighting").toObject().value("brightness").toInt(), 100);
        QCOMPARE(p.value("lighting").toObject().value("leds").toArray().size(), 13);
        QCOMPARE(p.value("lighting").toObject().value("leds").toArray().first().toString(), QString("#ff0000"));
        QCOMPARE(p.value("power").toObject().value("idle").toInt(), 60);
        QCOMPARE(p.value("power").toObject().value("lowBattery").toInt(), 25);
        QVERIFY(p.value("scroll").isObject());
    }

    void storePathsReadAndWrite()
    {
        QJsonObject o = Store::set({}, "lighting.zones.logo", "#123456");
        QCOMPARE(Store::get(o, "lighting.zones.logo").toString(), QString("#123456"));
        o = Store::set(o, "lighting.mode", "zones");
        QCOMPARE(Store::get(o, "lighting.zones.logo").toString(), QString("#123456"));
        QCOMPARE(Store::get(o, "lighting.mode").toString(), QString("zones"));
    }

    // Alert

    void alertComesAndGoes()
    {
        QTemporaryDir dir;
        Alert::setPathForTesting(dir.filePath("runtime/omarazer/alert"));
        QVERIFY(!Alert::color().isValid());
        QVERIFY(!Alert::clear());
        QVERIFY(Alert::set(QColor("red")));
        QCOMPARE(Alert::color(), QColor("#ff0000"));
        QVERIFY(Alert::set(QColor("#00ff00")));
        QCOMPARE(Alert::color(), QColor("#00ff00"));
        QVERIFY(Alert::clear());
        QVERIFY(!Alert::color().isValid());
        // Anything that isn't a color is no alert.
        write(Alert::path(), "<b>not a color</b>\n");
        QVERIFY(!Alert::color().isValid());
        QVERIFY(!Alert::set(QColor()));
        Alert::setPathForTesting({});
    }

    // Remapper

    void remapperWritesPresetAndAutoload()
    {
        QTemporaryDir dir;
        const QString sys = fakeMouseInSysfs(dir);
        const QString log = dir.filePath("calls.log");
        const QString control = fakeControl(dir, log);
        write(dir.filePath("ir/config.json"), R"({"version": "2.2.1", "autoload": {"Other Keyboard": "Gaming"}})");

        Remapper remapper(dir.filePath("ir"), control, sys);
        QCOMPARE(remapper.deviceKey(), QString("Razer Razer Basilisk V3 Pro 35K"));
        const QJsonArray mappings = Macros::preset(
            QJsonObject{{"BTN_SIDE", QJsonObject{{"action", "keys"}, {"keys", QJsonArray{"KEY_A"}}}}}, {});
        QVERIFY(remapper.apply(mappings, true));
        QCOMPARE(remapper.state(), QString("active"));

        QFile preset(remapper.presetPath());
        QVERIFY(preset.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(preset.readAll()).array(), mappings);
        const QJsonObject config = readJson(dir.filePath("ir/config.json"));
        QCOMPARE(config.value("version").toString(), QString("2.2.1"));
        QCOMPARE(config.value("autoload").toObject().value("Other Keyboard").toString(), QString("Gaming"));
        QCOMPARE(config.value("autoload").toObject().value("Razer Razer Basilisk V3 Pro 35K").toString(), QString("OmaRazer"));
        QVERIFY(readText(log).contains("--command start --device Razer Razer Basilisk V3 Pro 35K --preset OmaRazer"));

        // No mappings: stop injecting and drop the autoload entry.
        QVERIFY(remapper.apply({}, true));
        QCOMPARE(remapper.state(), QString("stopped"));
        QVERIFY(!readJson(dir.filePath("ir/config.json")).value("autoload").toObject().contains("Razer Razer Basilisk V3 Pro 35K"));
        QVERIFY(readText(log).contains("--command stop --device Razer Razer Basilisk V3 Pro 35K"));
    }

    void remapperReportsControlFailure()
    {
        QTemporaryDir dir;
        const QString control = dir.filePath("control");
        write(control, "#!/bin/sh\necho 'Daemon is not running' >&2\nexit 1\n");
        QFile::setPermissions(control, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        Remapper remapper(dir.filePath("ir"), control, fakeMouseInSysfs(dir));
        remapper.apply(Macros::preset(QJsonObject{{"BTN_SIDE", QJsonObject{{"action", "disabled"}}}}, {}), true);
        QCOMPARE(remapper.state(), QString("error"));
        QVERIFY(remapper.error().contains("Daemon is not running"));
    }

    void remapperCreatesVersionedConfig()
    {
        QTemporaryDir dir;
        Remapper remapper(dir.filePath("ir"), fakeControl(dir, dir.filePath("log")), fakeMouseInSysfs(dir));
        remapper.apply(Macros::preset(QJsonObject{{"BTN_SIDE", QJsonObject{{"action", "disabled"}}}}, {}), true);
        // Without a version input-remapper would migrate the preset as pre-2.0.
        QCOMPARE(readJson(dir.filePath("ir/config.json")).value("version").toString(), QString("2.0.0"));
    }

    // Backend, with no mouse and a fake remapper

    void backendStartsWithADefaultProfile()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        QCOMPARE(backend.activeProfile(), QString("Default"));
        QCOMPARE(backend.profiles(), QStringList{"Default"});
        QVERIFY(QFile::exists(dir.filePath("config.json")));
        QVERIFY(!backend.device()->available());
        QVERIFY(!backend.device()->problem().isEmpty());
    }

    void backendUndoesAndRedoes()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        backend.set("lighting.mode", "static");
        backend.set("lighting.color", "#ff0000");
        QCOMPARE(Store::get(backend.profileJson(), "lighting.color").toString(), QString("#ff0000"));
        backend.undo();
        QCOMPARE(Store::get(backend.profileJson(), "lighting.color").toString(), QString("#44d17a"));
        QCOMPARE(Store::get(backend.profileJson(), "lighting.mode").toString(), QString("static"));
        backend.redo();
        QCOMPARE(Store::get(backend.profileJson(), "lighting.color").toString(), QString("#ff0000"));
    }

    void backendKeepsLightingPresets()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        auto presetsFor = [&](const QString &mode) {
            QJsonArray out;
            for (const auto &p : backend.lightingPresetsJson())
                if (p.toObject().value("mode").toString() == mode && !p.toObject().value("builtin").toBool())
                    out.append(p);
            return out;
        };

        // Save the per-LED colors under a name; it shows as active.
        backend.set("lighting.mode", "custom");
        backend.setLed(2, "#ff0000");
        const QString id = backend.saveLightingPreset("Red corner");
        QVERIFY(!id.isEmpty());
        QCOMPARE(presetsFor("custom").size(), 1);
        QVERIFY(presetsFor("custom").first().toObject().value("active").toBool());

        // Saving under the same name (any case) updates it in place.
        backend.setLed(3, "#00ff00");
        QCOMPARE(backend.saveLightingPreset("red CORNER"), id);
        QCOMPARE(presetsFor("custom").size(), 1);

        // Change the LEDs and the effect, then bring the preset back.
        backend.setLed(2, "#0000ff");
        backend.set("lighting.mode", "spectrum");
        QVERIFY(backend.applyLightingPreset(id));
        QCOMPARE(Store::get(backend.profileJson(), "lighting.mode").toString(), QString("custom"));
        const QJsonArray leds = Store::get(backend.profileJson(), "lighting.leds").toArray();
        QCOMPARE(leds[2].toString(), QString("#ff0000"));
        QCOMPARE(leds[3].toString(), QString("#00ff00"));

        // Presets are per effect, and deleting one is undoable.
        backend.set("lighting.mode", "static");
        QCOMPARE(presetsFor("static").size(), 0);
        QVERIFY(backend.saveLightingPreset({}).size() > 0);
        QCOMPARE(presetsFor("static").first().toObject().value("name").toString(), QString("Preset 1"));
        backend.deleteLightingPreset(id);
        QCOMPARE(presetsFor("custom").size(), 0);
        backend.undo();
        QCOMPARE(presetsFor("custom").size(), 1);

        // Built-in presets apply too, and effects without settings can't save.
        QVERIFY(backend.applyLightingPreset("builtin:rainbow"));
        QCOMPARE(Store::get(backend.profileJson(), "lighting.leds").toArray().first().toString(), QString("#ff0000"));
        backend.set("lighting.mode", "off");
        QVERIFY(backend.saveLightingPreset("Nope").isEmpty());
    }

    void backendCoalescesDrags()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        for (int v = 10; v <= 60; v += 10)
            backend.set("lighting.brightness", v);
        backend.undo();
        QCOMPARE(Store::get(backend.profileJson(), "lighting.brightness").toInt(), 75);
        QVERIFY(!backend.canUndo());
    }

    void backendManagesProfiles()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        backend.set("pollRate", 500);
        QVERIFY(backend.newProfile("Gaming", true));
        QCOMPARE(backend.activeProfile(), QString("Gaming"));
        QCOMPARE(backend.profileJson().value("pollRate").toInt(), 500);
        QVERIFY(!backend.newProfile("Gaming"));
        backend.set("pollRate", 1000);
        QVERIFY(backend.switchProfile("Default"));
        QCOMPARE(backend.profileJson().value("pollRate").toInt(), 500);
        QVERIFY(backend.renameProfile("Gaming", "Games"));
        QCOMPARE(backend.profiles(), (QStringList{"Default", "Games"}));
        QVERIFY(backend.deleteProfile("Games"));
        QVERIFY(!backend.deleteProfile("Default"));
    }

    void backendDeletingAMacroResetsItsButtons()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        const QString id = backend.saveMacro(QVariantMap{{"name", "Jump"}, {"steps", QVariantList{}}});
        backend.setBinding("BTN_SIDE", QVariantMap{{"action", "macro"}, {"macro", id}});
        QVERIFY(backend.profileJson().value("buttons").toObject().contains("BTN_SIDE"));
        backend.deleteMacro(id);
        QVERIFY(backend.macros().isEmpty());
        QVERIFY(!backend.profileJson().value("buttons").toObject().contains("BTN_SIDE"));
    }

    void backendRemembersLearnedButtons()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        backend.setBinding("BTN_TASK", QVariantMap{{"action", "default"}});
        const QVariantList buttons = backend.buttons();
        QCOMPARE(buttons.last().toMap().value("id").toString(), QString("BTN_TASK"));
        QVERIFY(buttons.last().toMap().value("learned").toBool());
        backend.forgetButton("BTN_TASK");
        QCOMPARE(backend.buttons().last().toMap().value("id").toString(), QString("DPI_BUTTON"));
    }

    void backendSavesAtomically()
    {
        QTemporaryDir dir;
        {
            Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
            backend.set("pollRate", 125);
        }
        const QJsonObject saved = readJson(dir.filePath("config.json"));
        QCOMPARE(saved.value("profiles").toObject().value("Default").toObject().value("pollRate").toInt(), 125);
    }

    // Theme and translator (from the Omarchy app template)

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeReadsTheWholePalette()
    {
        QTemporaryDir dir;
        write(dir.path() + "/theme/colors.toml",
              "mode = \"light\"\naccent = \"#1e66f5\"\nbackground = \"#eff1f5\"\nforeground = \"#4c4f69\"\n"
              "bright_foreground = \"#11111b\"\nred = \"#d20f39\"\n"
              "hyprland_active_border = \"rgba(6f97bccc) rgba(b9c3cecc) 45deg\"\n");
        Theme theme(dir.path());
        QVERIFY(!theme.dark());
        QCOMPARE(theme.background().name(), QString("#eff1f5"));
        QCOMPARE(theme.textStrong().name(), QString("#11111b"));
        QCOMPARE(theme.danger().name(), QString("#d20f39"));
        QCOMPARE(theme.gradient(), (QStringList{"#6f97bc", "#b9c3ce"}));
        // Names the theme leaves out are still filled in.
        QVERIFY(theme.raised().isValid());
        QCOMPARE(theme.palette().size(), 7);
    }

    void themeReadsOlderColorFiles()
    {
        QTemporaryDir dir;
        write(dir.path() + "/theme/colors.toml",
              "accent = \"#7aa2f7\"\nbackground = \"#1a1b26\"\nforeground = \"#a9b1d6\"\ncolor1 = \"#f7768e\"\ncolor9 = \"#ff899d\"\n");
        Theme theme(dir.path());
        QVERIFY(theme.dark());
        QCOMPARE(theme.danger().name(), QString("#f7768e"));
        QVERIFY(theme.sunken().lightness() < theme.background().lightness());
    }

    void themeLightsTheMouse()
    {
        QTemporaryDir dir;
        write(dir.path() + "/theme/colors.toml",
              "accent = \"#7ea3c4\"\nred = \"#ff0000\"\nmagenta = \"#ff00ff\"\n"
              "hyprland_active_border = \"rgba(0000ffff) rgba(00ff00ff) 45deg\"\n");
        Theme theme(dir.path());

        const QStringList accent = theme.ledColors("accent", false);
        QCOMPARE(accent.size(), 13);
        QCOMPARE(accent.count(accent.first()), 13);
        QCOMPARE(accent.first(), QString("#7ea3c4"));

        // The underglow runs from the first palette color to the last.
        const QStringList palette = theme.ledColors("palette", false);
        QCOMPARE(palette[0], QString("#7ea3c4"));
        QCOMPARE(palette[2], QString("#ff0000"));
        QCOMPARE(palette[12], QString("#ff00ff"));

        // The wheel (LED 1) and logo (LED 0) take the gradient's two ends.
        const QStringList gradient = theme.ledColors("gradient", false);
        QCOMPARE(gradient[1], QString("#0000ff"));
        QCOMPARE(gradient[0], QString("#00ff00"));
        QCOMPARE(gradient[2], QString("#0000ff"));
        QCOMPARE(gradient[12], QString("#00ff00"));

        // Vivid keeps the hue but drives the LED at full strength.
        const QColor vivid(theme.ledColors("accent", true).first());
        QCOMPARE(vivid.value(), 255);
        QVERIFY(vivid.hsvSaturation() > QColor("#7ea3c4").hsvSaturation());
        QCOMPARE(qAbs(vivid.hsvHue() - QColor("#7ea3c4").hsvHue()) <= 2, true);
    }

    // Spectrum and wave with the user's colors

    void cycleBlendsAndWraps()
    {
        const QList<QColor> stops{QColor("#ff0000"), QColor("#0000ff")};
        QCOMPARE(Cycle::at(stops, 0).name(), QString("#ff0000"));
        QCOMPARE(Cycle::at(stops, 0.5).name(), QString("#0000ff"));
        QCOMPARE(Cycle::at(stops, 0.25).name(), QString("#800080"));
        QCOMPARE(Cycle::at(stops, 1.0).name(), QString("#ff0000"));
        QCOMPARE(Cycle::at(stops, -0.5).name(), QString("#0000ff"));
    }

    void cycleFramesFollowSpeedAndDirection()
    {
        QJsonObject l{{"mode", "spectrum"},
                      {"spectrum", QJsonObject{{"source", "custom"}, {"colors", QJsonArray{"#ff0000", "#0000ff"}}, {"seconds", 4}}},
                      {"wave", QJsonObject{{"source", "custom"}, {"colors", QJsonArray{"#ff0000", "#0000ff"}}, {"seconds", 2}}},
                      {"waveDirection", 1}};
        QVERIFY(Cycle::animated(l));
        // Spectrum: every LED the same, half a cycle in after 2 of 4 seconds.
        QList<QColor> f = Cycle::frame(l, 2);
        QCOMPARE(f.size(), 13);
        QCOMPARE(f.count(f.first()), 13);
        QCOMPARE(f.first().name(), QString("#0000ff"));

        // Wave: the first and last underglow LEDs are a whole cycle apart,
        // and the two directions mirror each other.
        l.insert("mode", "wave");
        f = Cycle::frame(l, 0.5);
        QCOMPARE(f[2], f[12]);
        QVERIFY(f[2] != f[4]);
        l.insert("waveDirection", 2);
        const QList<QColor> back = Cycle::frame(l, 0.5);
        QVERIFY(back[4] != f[4]);

        // The mouse's own rainbow isn't animated by OmaRazer.
        l.insert("wave", QJsonObject{{"source", "mouse"}});
        QVERIFY(!Cycle::animated(l));
    }

    void cycleSettingsAreChecked()
    {
        QJsonObject spectrum{{"source", "weird"}, {"colors", QJsonArray{"#ff0000"}}, {"seconds", 500}};
        QJsonObject wave{{"source", "custom"}, {"colors", QJsonArray{"#FF0000", "nope", "#00ff00"}}, {"seconds", 0.1}};
        QJsonObject lighting{{"spectrum", spectrum}, {"wave", wave}};
        const QJsonObject p = Store::normalized(QJsonObject{{"lighting", lighting}}, 35000, 13);
        QCOMPARE(Store::get(p, "lighting.spectrum.source").toString(), QString("mouse"));
        QCOMPARE(Store::get(p, "lighting.spectrum.colors").toArray(), Cycle::rainbow());
        QCOMPARE(Store::get(p, "lighting.spectrum.seconds").toDouble(), 60.0);
        QCOMPARE(Store::get(p, "lighting.wave.colors").toArray(), (QJsonArray{"#ff0000", "#00ff00"}));
        QCOMPARE(Store::get(p, "lighting.wave.seconds").toDouble(), 0.5);
    }

    void cyclePresetsSaveAndApply()
    {
        QTemporaryDir dir;
        Backend backend(nullptr, dir.filePath("config.json"), nullptr, offlineDevice(), offlineRemapper(dir));
        backend.set("lighting.mode", "wave");
        backend.set("lighting.wave.source", "custom");
        backend.set("lighting.wave.colors", QStringList{"#123456", "#654321"});
        backend.set("lighting.wave.seconds", 7.5);
        const QString id = backend.saveLightingPreset("Mine");
        backend.set("lighting.wave.source", "mouse");
        backend.set("lighting.mode", "spectrum");
        QVERIFY(backend.applyLightingPreset(id));
        QCOMPARE(Store::get(backend.profileJson(), "lighting.mode").toString(), QString("wave"));
        QCOMPARE(Store::get(backend.profileJson(), "lighting.wave.source").toString(), QString("custom"));
        QCOMPARE(Store::get(backend.profileJson(), "lighting.wave.seconds").toDouble(), 7.5);
        // A built-in cycle shows as active once applied.
        QVERIFY(backend.applyLightingPreset("builtin:spectrum-ocean"));
        bool active = false;
        for (const auto &p : backend.lightingPresetsJson())
            if (p.toObject().value("id").toString() == "builtin:spectrum-ocean")
                active = p.toObject().value("active").toBool();
        QVERIFY(active);
    }

    void accentLightingBecomesTheThemeMode()
    {
        const QJsonObject p = Store::normalized(QJsonObject{{"lighting", QJsonObject{{"mode", "accent"}}}}, 35000, 13);
        QCOMPARE(Store::get(p, "lighting.mode").toString(), QString("theme"));
        QCOMPARE(Store::get(p, "lighting.themeStyle").toString(), QString("accent"));
        QCOMPARE(Store::get(p, "lighting.vivid").toBool(), true);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})");
        write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})");
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
    }

private:
    static RazerDevice *offlineDevice()
    {
        return new RazerDevice(nullptr, "org.omarazer.tests.nobody");
    }

    static Remapper *offlineRemapper(QTemporaryDir &dir)
    {
        return new Remapper(dir.filePath("ir"), fakeControl(dir, dir.filePath("remapper.log")), dir.filePath("nosys"));
    }

    static QString fakeControl(QTemporaryDir &dir, const QString &log)
    {
        const QString path = dir.filePath("control");
        write(path, ("#!/bin/sh\necho \"$*\" >> '" + log + "'\n").toUtf8());
        QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        return path;
    }

    static QString fakeMouseInSysfs(QTemporaryDir &dir)
    {
        const QString sys = dir.filePath("sys");
        const QStringList names{"Razer Razer Basilisk V3 Pro 35K", "Razer Razer Basilisk V3 Pro 35K Keyboard"};
        for (int i = 0; i < names.size(); ++i) {
            const QString device = QString("%1/event%2/device").arg(sys).arg(i);
            QDir().mkpath(device + "/id");
            write(device + "/name", names[i].toUtf8() + "\n");
            write(device + "/id/vendor", "1532\n");
            write(device + "/id/product", "00cd\n");
        }
        QDir().mkpath(sys + "/event9/device/id");
        write(sys + "/event9/device/name", "Some Keyboard\n");
        write(sys + "/event9/device/id/vendor", "046d\n");
        return sys;
    }

    static void write(const QString &path, const QByteArray &contents)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }

    static QString readText(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

    static QJsonObject readJson(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
    }
};

QTEST_MAIN(OmarazerTests)
#include "omarazer_tests.moc"
