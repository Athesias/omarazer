// The command-line side follows Hype's src/cli.cpp: every command works
// without a display, takes --json, and exits 0 or 1 with errors on stderr.
#include "cli.h"

#include "backend.h"
#include "macros.h"
#include "store.h"
#include "theme.h"

#include <QDir>
#include <QElapsedTimer>
#include <QThread>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

static QTextStream out(stdout), err(stderr);

static const char *Usage =
    "OmaRazer: control a Razer Basilisk V3 Pro 35K.\n"
    "\n"
    "Usage:\n"
    "  omarazer [open]                  Open the window\n"
    "  omarazer status [--json]         Battery, DPI, polling rate, profile\n"
    "  omarazer apply [--wait SECONDS]  Apply the active profile to the mouse\n"
    "  omarazer profile [NAME] [--json] List profiles, or switch to NAME\n"
    "  omarazer dpi STAGE|next|prev     Switch DPI stage (1-5)\n"
    "  omarazer lighting MODE [COLOR]   static #rrggbb, spectrum, wave, accent, off\n"
    "  omarazer theme-sync              Re-apply lighting if it follows the theme\n"
    "  omarazer preset                  Print the input-remapper preset for the buttons\n"
    "  omarazer skill install           Install the agent skill to ~/.claude/skills\n";

static int fail(const QString &message, bool json) {
    if (json)
        err << QJsonDocument(QJsonObject{{"ok", false}, {"error", message}}).toJson(QJsonDocument::Compact) << "\n";
    else
        err << "omarazer: " << message << "\n";
    return 1;
}

static QJsonObject status(Backend &backend) {
    RazerDevice *d = backend.device();
    const QJsonObject profile = backend.profileJson();
    QJsonObject s{
        {"ok", d->available()},
        {"profile", backend.activeProfile()},
        {"profiles", QJsonArray::fromStringList(backend.profiles())},
        {"lighting", profile.value("lighting").toObject().value("mode")},
        {"remapper", backend.remapper()->state()},
    };
    if (!d->available()) {
        s.insert("problem", d->problem());
        s.insert("detail", d->problemDetail());
        return s;
    }
    s.insert("device", d->name());
    s.insert("awake", d->awake());
    s.insert("serial", d->serial());
    s.insert("firmware", d->firmware());
    s.insert("battery", d->battery());
    s.insert("charging", d->charging());
    s.insert("dpi", QJsonArray{d->dpiX(), d->dpiY()});
    s.insert("stage", d->activeStage());
    s.insert("stages", QJsonArray::fromVariantList(d->stages()));
    s.insert("pollRate", d->pollRate());
    return s;
}

int runCli(int argc, char *argv[]) {
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);
    const bool json = args.removeAll("--json") > 0;
    if (args.isEmpty() || args.first() == "open")
        return -1;
    const QString command = args.takeFirst();

    if (command == "--help" || command == "-h" || command == "help") {
        out << Usage;
        return 0;
    }
    if (command == "--version" || command == "-v") {
        out << "omarazer 0.1.0\n";
        return 0;
    }
    if (command == "skill") {
        if (args.value(0) != "install")
            return fail("usage: omarazer skill install", json);
        const QString dir = QDir::homePath() + "/.claude/skills/omarazer";
        QDir().mkpath(dir);
        QFile source(":/skill/SKILL.md"), target(dir + "/SKILL.md");
        if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly) || target.write(source.readAll()) < 0)
            return fail("could not write " + target.fileName(), json);
        out << (json ? QJsonDocument(QJsonObject{{"ok", true}, {"path", target.fileName()}}).toJson(QJsonDocument::Compact) + "\n"
                     : "Installed " + target.fileName() + "\n");
        return 0;
    }

    static const QStringList known{"status", "apply", "profile", "dpi", "lighting", "theme-sync", "preset"};
    if (!known.contains(command)) {
        err << "omarazer: unknown command '" << command << "'\n\n" << Usage;
        return 1;
    }

    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    app.setApplicationName("omarazer");
    Theme theme;
    Backend backend(&theme);
    RazerDevice *device = backend.device();

    auto done = [&](const QJsonObject &result, const QString &text) {
        out << (json ? QString::fromUtf8(QJsonDocument(result).toJson(QJsonDocument::Compact)) : text) << "\n";
        out.flush();
        return 0;
    };

    if (command == "status") {
        const QJsonObject s = status(backend);
        if (json) {
            done(s, {});
            return device->available() ? 0 : 1;
        }
        if (!device->available())
            return fail(device->problem() + ". " + device->problemDetail(), false);
        if (!device->awake())
            return done(s, device->name() + "\n  Asleep. Move the mouse to wake it up.");
        QString text = QString("%1\n  Battery   %2%%3\n  DPI       %4 x %5 (stage %6)\n  Polling   %7 Hz\n  Profile   %8\n  Lighting  %9")
                           .arg(device->name()).arg(device->battery()).arg(device->charging() ? " (charging)" : "")
                           .arg(device->dpiX()).arg(device->dpiY()).arg(device->activeStage())
                           .arg(device->pollRate()).arg(backend.activeProfile())
                           .arg(s.value("lighting").toString());
        return done(s, text);
    }

    if (command == "preset") {
        const QJsonArray preset = Macros::preset(backend.profileJson().value("buttons").toObject(),
                                                 backend.document().value("macros").toArray());
        out << QJsonDocument(preset).toJson(json ? QJsonDocument::Compact : QJsonDocument::Indented);
        return 0;
    }

    if (command == "profile") {
        if (args.isEmpty()) {
            QString text;
            for (const auto &p : backend.profiles())
                text += (p == backend.activeProfile() ? "* " : "  ") + p + "\n";
            return done(QJsonObject{{"ok", true}, {"active", backend.activeProfile()},
                                    {"profiles", QJsonArray::fromStringList(backend.profiles())}}, text.trimmed());
        }
        const QString name = args.join(' ');
        if (!backend.profiles().contains(name))
            return fail("no profile named '" + name + "'", json);
        backend.switchProfile(name);
        backend.applyAll(true);
        return done(QJsonObject{{"ok", true}, {"active", name}}, "Switched to " + name);
    }

    // At login the mouse is often asleep; apply --wait keeps checking until
    // it wakes (or the time runs out) instead of giving up at once.
    if (command == "apply" && args.value(0) == "--wait") {
        const int seconds = qMax(1, args.value(1).toInt());
        QElapsedTimer waited;
        waited.start();
        while (!device->awake() && waited.elapsed() < seconds * 1000) {
            QThread::msleep(2000);
            device->available() ? device->refreshLive() : device->refresh();
        }
    }

    if (!device->available())
        return fail(device->problem() + ". " + device->problemDetail(), json);
    if (!device->awake())
        return fail("The mouse is asleep. Move it to wake it up, then try again.", json);

    if (command == "apply") {
        const bool ok = backend.applyAll(true);
        if (!ok)
            return fail(device->lastError().isEmpty() ? backend.remapper()->error() : device->lastError(), json);
        return done(QJsonObject{{"ok", true}, {"profile", backend.activeProfile()}}, "Applied " + backend.activeProfile());
    }

    if (command == "theme-sync") {
        if (backend.profileJson().value("lighting").toObject().value("mode").toString() == "accent")
            backend.applyLighting();
        return done(QJsonObject{{"ok", true}}, {});
    }

    if (command == "dpi") {
        const QString what = args.value(0);
        const int count = backend.profileJson().value("dpi").toObject().value("stages").toArray().size();
        if (what == "next")
            backend.cycleStage(1);
        else if (what == "prev")
            backend.cycleStage(-1);
        else if (what.toInt() >= 1 && what.toInt() <= count)
            backend.selectStage(what.toInt());
        else
            return fail(QString("usage: omarazer dpi 1-%1|next|prev").arg(count), json);
        const int stage = backend.profileJson().value("dpi").toObject().value("active").toInt();
        return done(QJsonObject{{"ok", true}, {"stage", stage}, {"dpi", QJsonArray{device->dpiX(), device->dpiY()}}},
                    QString("Stage %1: %2 DPI").arg(stage).arg(device->dpiX()));
    }

    if (command == "lighting") {
        const QString mode = args.value(0);
        static const QStringList modes{"static", "spectrum", "wave", "accent", "off"};
        if (!modes.contains(mode))
            return fail("usage: omarazer lighting static #rrggbb|spectrum|wave|accent|off", json);
        if (mode == "static") {
            const QColor color(args.value(1));
            if (!color.isValid())
                return fail("static needs a color, like #44d17a", json);
            backend.set("lighting.color", color.name());
        }
        backend.set("lighting.mode", mode);
        if (!device->lastError().isEmpty())
            return fail(device->lastError(), json);
        return done(QJsonObject{{"ok", true}, {"mode", mode}}, "Lighting: " + mode);
    }
    return 1;
}
