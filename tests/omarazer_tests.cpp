#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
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
        QCOMPARE(backend.buttons().last().toMap().value("id").toString(), QString("BTN_SIDE"));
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
