#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include "backend.h"
#include "theme.h"
#include "translator.h"

// Screenshots for the docs, against whatever answers as org.razer (a
// stand-in daemon on a private bus). argv: themeDir outDir
struct Scene { QString name; int page; int height; std::function<void()> setup; int wait = 900; };

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material");
    QTemporaryDir tmp;
    Translator translator;
    Theme theme(argv[1]);
    const QString out = argv[2];
    auto *device = new RazerDevice(nullptr);
    auto *remapper = new Remapper(tmp.filePath("ir"), "/bin/true", tmp.filePath("nosys"));
    Backend backend(&theme, tmp.filePath("config.json"), nullptr, device, remapper);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!win) return 1;
    auto child = [&](const char *name) { return win->findChild<QObject *>(name); };
    auto keys = [](QStringList k) { return QVariantMap{{"action", "keys"}, {"keys", k}}; };

    QList<Scene> scenes{
        {"overview", 0, 860, [&] {
            backend.set("lighting.mode", QString("theme"));
            backend.set("lighting.themeStyle", QString("gradient"));
        }},
        {"performance", 1, 860, [] {}},
        {"lighting-theme", 2, 1180, [] {}},
        {"lighting-per-led", 2, 1180, [&] {
            backend.applyLightingPreset("builtin:aurora");
            backend.saveLightingPreset("Desk glow");
        }, 4200},
        {"lighting-wave", 2, 1180, [&] {
            backend.applyLightingPreset("builtin:wave-synthwave");
        }},
        {"buttons", 3, 1000, [&] {
            backend.setBinding("BTN_EXTRA", keys({"KEY_LEFTCTRL", "KEY_C"}));
            backend.setBinding("BTN_SIDE", keys({"KEY_LEFTCTRL", "KEY_V"}));
            backend.setBinding("TILT_LEFT", keys({"KEY_LEFTMETA", "KEY_LEFTBRACE"}));
            backend.setBinding("TILT_RIGHT", keys({"KEY_LEFTMETA", "KEY_RIGHTBRACE"}));
            if (auto *p = child("buttonsPage")) p->setProperty("selected", "BTN_EXTRA");
        }},
        {"buttons-hypershift", 3, 1000, [&] {
            backend.setTakeOverButtons(true);
            backend.setHypershiftButton("MULTI_TRIGGER");
            backend.setBinding("WHEEL_UP", keys({"KEY_VOLUMEUP"}), true);
            backend.setBinding("WHEEL_DOWN", keys({"KEY_VOLUMEDOWN"}), true);
            backend.setBinding("BTN_MIDDLE", keys({"KEY_PLAYPAUSE"}), true);
            backend.setBinding("BTN_RIGHT", keys({"KEY_LEFTMETA", "KEY_W"}), true);
            if (auto *p = child("buttonsPage")) { p->setProperty("editingLayer", "hypershift"); p->setProperty("selected", "WHEEL_UP"); }
        }},
        {"buttons-onboard", 3, 1160, [&] {
            if (auto *p = child("buttonsPage")) { p->setProperty("editingLayer", "normal"); p->setProperty("selected", "DPI_BUTTON"); }
        }},
        {"macros", 4, 900, [&] {
            QVariantList steps{
                QVariantMap{{"type", "down"}, {"key", "KEY_LEFTCTRL"}},
                QVariantMap{{"type", "tap"}, {"key", "KEY_A"}},
                QVariantMap{{"type", "up"}, {"key", "KEY_LEFTCTRL"}},
                QVariantMap{{"type", "wait"}, {"ms", 80}},
                QVariantMap{{"type", "tap"}, {"key", "KEY_DELETE"}},
            };
            backend.saveMacro(QVariantMap{{"name", "Clear the field"}, {"mode", "once"}, {"repeat", 1}, {"steps", steps}});
            backend.saveMacro(QVariantMap{{"name", "Sign-off"}, {"mode", "once"}, {"repeat", 1},
                                          {"steps", QVariantList{QVariantMap{{"type", "text"}, {"text", "Thanks, talk soon!"}}}}});
        }},
        {"power-scroll", 5, 860, [] {}},
        {"profiles", 6, 860, [&] {
            backend.newProfile("Gaming");
            backend.newProfile("Work");
            backend.switchProfile("Default");
        }},
    };

    QTimer t; t.setSingleShot(true);
    int i = -1;
    QObject::connect(&t, &QTimer::timeout, [&] {
        if (i >= 0) win->grabWindow().save(out + "/" + scenes[i].name + ".png");
        if (++i >= scenes.size()) { app.quit(); return; }
        scenes[i].setup();
        win->setHeight(scenes[i].height);
        win->setProperty("page", scenes[i].page);
        t.start(scenes[i].wait);
    });
    t.start(900);
    return app.exec();
}
