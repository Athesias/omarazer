// OmaRazer: one window for everything a Razer Basilisk V3 Pro 35K can do on
// Linux. Lighting, DPI, polling, power and scroll go through OpenRazer;
// button remaps and macros go through input-remapper.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

#include "backend.h"
#include "cli.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    const int cli = runCli(argc, argv);
    if (cli >= 0)
        return cli;

    QGuiApplication app(argc, argv);
    app.setApplicationName("omarazer");
    app.setApplicationVersion("0.1.0");

    // Matches the window to omarazer.desktop, so the compositor (Wayland
    // app_id) and the launcher pick up the installed icon.
    app.setDesktopFileName("omarazer");
    app.setWindowIcon(QIcon::fromTheme("omarazer"));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend(&theme);
    // The window is the truth: the mouse and the remapper start out doing
    // what it shows.
    backend.applyAll();

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
