// The command-line side follows Hype's src/cli.cpp: every command works
// without a display, takes --json, and exits 0 or 1 with errors on stderr.
#include "cli.h"

#include "backend.h"
#include "lightingservice.h"
#include "macros.h"
#include "store.h"
#include "theme.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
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
    "  omarazer lighting MODE [ARG]     static #rrggbb, spectrum, wave, off,\n"
    "                                   theme [accent|palette|gradient]\n"
    "  omarazer lighting spectrum|wave [rainbow | COLOR,COLOR,... [SECONDS]]\n"
    "                                   the mouse's own rainbow, or your colors,\n"
    "                                   SECONDS for one full cycle\n"
    "  omarazer lighting preset [NAME]  list lighting presets, or apply one\n"
    "  omarazer service                 Animate custom spectrum and wave, and keep\n"
    "                                   driver mode on through sleep (started by\n"
    "                                   OmaRazer when needed)\n"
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

    static const QStringList known{"status", "apply", "profile", "dpi", "lighting", "theme-sync", "preset", "service"};
    if (!known.contains(command)) {
        err << "omarazer: unknown command '" << command << "'\n\n" << Usage;
        return 1;
    }

    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    app.setApplicationName("omarazer");
    if (command == "service")
        return runLightingService(args.value(0) == "--lighting" ? args.value(1) : QString(),
                                  args.contains("--driver-mode"));
    Theme theme;
    Backend backend(&theme);
    RazerDevice *device = backend.device();

    auto done = [&](const QJsonObject &result, const QString &text) {
        // A round trip to the bus, so a message to the lighting service is
        // out before this process exits.
        if (auto *bus = QDBusConnection::sessionBus().interface())
            bus->isServiceRegistered(LightingService::Name);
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
                                                 backend.document().value("macros").toArray(),
                                                 backend.profileJson().value("hypershift").toObject());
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

    const bool presetCommand = command == "lighting" && args.value(0) == "preset";
    if (presetCommand && args.size() == 1) {
        QString text;
        QJsonArray list;
        for (const auto &value : backend.lightingPresetsJson()) {
            const QJsonObject p = value.toObject();
            text += QString("%1 %2  (%3%4)\n").arg(p.value("active").toBool() ? "*" : " ", p.value("name").toString(),
                                                p.value("mode").toString(), p.value("builtin").toBool() ? ", built in" : "");
            list.append(QJsonObject{{"name", p.value("name")}, {"mode", p.value("mode")},
                                    {"builtin", p.value("builtin")}, {"active", p.value("active")}});
        }
        text.chop(1);
        return done(QJsonObject{{"ok", true}, {"presets", list}}, text);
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
        if (backend.profileJson().value("lighting").toObject().value("mode").toString() == "theme")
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
        if (presetCommand) {
            const QString name = args.mid(1).join(' ');
            for (const auto &value : backend.lightingPresetsJson()) {
                const QJsonObject p = value.toObject();
                if (p.value("name").toString().compare(name, Qt::CaseInsensitive) != 0)
                    continue;
                backend.applyLightingPreset(p.value("id").toString());
                if (!device->lastError().isEmpty())
                    return fail(device->lastError(), json);
                return done(QJsonObject{{"ok", true}, {"preset", p.value("name")}, {"mode", p.value("mode")}},
                            "Lighting: " + p.value("name").toString());
            }
            return fail("no lighting preset named '" + name + "' (see: omarazer lighting preset)", json);
        }
        QString mode = args.value(0);
        QString style = args.value(1);
        // "accent" is kept from before the theme mode had styles.
        if (mode == "accent") {
            mode = "theme";
            style = "accent";
        }
        static const QStringList modes{"static", "spectrum", "wave", "theme", "off"};
        if (!modes.contains(mode))
            return fail("usage: omarazer lighting static #rrggbb|spectrum|wave [rainbow|COLORS [SECONDS]]|theme [accent|palette|gradient]|off", json);
        if (mode == "static") {
            const QColor color(args.value(1));
            if (!color.isValid())
                return fail("static needs a color, like #44d17a", json);
            backend.set("lighting.color", color.name());
        }
        if ((mode == "spectrum" || mode == "wave") && !style.isEmpty()) {
            if (style == "rainbow") {
                backend.set("lighting." + mode + ".source", "mouse");
            } else {
                QStringList colors;
                for (const auto &c : style.split(',', Qt::SkipEmptyParts)) {
                    const QColor color(c.trimmed());
                    if (!color.isValid())
                        return fail("not a color: " + c, json);
                    colors << color.name();
                }
                if (colors.size() < 2 || colors.size() > 8)
                    return fail(mode + " takes 2 to 8 colors, like \"#ff0000,#0000ff\"", json);
                backend.set("lighting." + mode + ".colors", colors);
                if (!args.value(2).isEmpty()) {
                    bool number = false;
                    const double seconds = args.value(2).toDouble(&number);
                    if (!number || seconds < 0.5 || seconds > 60)
                        return fail("SECONDS is one full cycle, from 0.5 to 60", json);
                    backend.set("lighting." + mode + ".seconds", seconds);
                }
                backend.set("lighting." + mode + ".source", "custom");
            }
        }
        if (mode == "theme" && !style.isEmpty()) {
            if (!QStringList{"accent", "palette", "gradient"}.contains(style))
                return fail("theme takes accent, palette or gradient", json);
            backend.set("lighting.themeStyle", style);
        }
        backend.set("lighting.mode", mode);
        if (!device->lastError().isEmpty())
            return fail(device->lastError(), json);
        if (mode == "theme") {
            const QString used = backend.profileJson().value("lighting").toObject().value("themeStyle").toString();
            return done(QJsonObject{{"ok", true}, {"mode", mode}, {"style", used}}, "Lighting: theme (" + used + ")");
        }
        return done(QJsonObject{{"ok", true}, {"mode", mode}}, "Lighting: " + mode);
    }
    return 1;
}
