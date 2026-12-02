// Theme watching follows Omacut (MIT, David Heinemeier Hansson).
#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <cmath>

Theme::Theme(const QString &directory, QObject *parent, const QString &hyprctl)
    : QObject(parent),
      m_directory(directory.isEmpty() ? QDir::homePath() + "/.local/state/omarchy/current" : directory) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);

    // Corners follow Hyprland's effective rounding, which themes and personal
    // overrides can both set, so ask hyprctl rather than reading its config.
    // Without Hyprland the corners stay sharp, like Omarchy's default.
    m_hyprctl = !hyprctl.isEmpty() ? hyprctl
              : directory.isEmpty() && !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE")
                  ? QStandardPaths::findExecutable("hyprctl") : QString();
    m_roundingTimeout.setSingleShot(true);
    m_roundingTimeout.setInterval(500);
    connect(&m_roundingTimeout, &QTimer::timeout, &m_roundingProcess, &QProcess::kill);
    connect(&m_roundingProcess, &QProcess::errorOccurred, this, [this] { m_roundingTimeout.stop(); });
    connect(&m_roundingProcess, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_roundingTimeout.stop();
        const auto value = QJsonDocument::fromJson(m_roundingProcess.readAllStandardOutput()).object().value("int");
        if (code != 0 || status != QProcess::NormalExit || !value.isDouble() || value.toInt(-1) < 0)
            return;
        if (value.toInt() != m_radius) {
            m_radius = value.toInt();
            emit changed();
        }
    });
    m_roundingPoll.setInterval(1000);
    connect(&m_roundingPoll, &QTimer::timeout, this, &Theme::refreshRounding);
    if (!m_hyprctl.isEmpty())
        m_roundingPoll.start();
    reload();
}

Theme::~Theme() {
    if (m_roundingProcess.state() != QProcess::NotRunning) {
        m_roundingProcess.kill();
        m_roundingProcess.waitForFinished(1000);
    }
}

void Theme::refreshRounding() {
    if (m_hyprctl.isEmpty() || m_roundingProcess.state() != QProcess::NotRunning)
        return;
    m_roundingProcess.start(m_hyprctl, {"-j", "getoption", "decoration:rounding"});
    m_roundingTimeout.start();
}

namespace {
// What the window looked like before Omarchy: used for any name a theme
// leaves out that can't be worked out from the ones it has.
const QHash<QString, QString> Fallback{
    {"mode", "dark"},
    {"accent", "#FFD60A"},
    {"background", "#0e0e10"},
    {"foreground", "#c8c8ce"},
    {"red", "#ff5a4f"},
    {"orange", "#ff7a00"},
    {"yellow", "#ffd60a"},
    {"green", "#44d17a"},
    {"cyan", "#00e5ff"},
    {"blue", "#2a6bff"},
    {"magenta", "#ff3fb4"},
};

double luminance(const QColor &c) {
    auto linear = [](double v) { return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); };
    return .2126 * linear(c.redF()) + .7152 * linear(c.greenF()) + .0722 * linear(c.blueF());
}

QString hex(const QColor &c) { return c.name(); }
} // namespace

QColor Theme::mix(const QColor &a, const QColor &b, double t) {
    t = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

QString Theme::onColor(const QColor &color) {
    return luminance(color) > .179 ? "black" : "white";
}

QHash<QString, QString> Theme::readColors(const QString &path) {
    QHash<QString, QString> raw;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        const QRegularExpression line(R"re(^\s*([A-Za-z0-9_]+)\s*=\s*["']([^"']*)["'])re",
                                      QRegularExpression::MultilineOption);
        auto it = line.globalMatch(QString::fromUtf8(file.readAll()));
        while (it.hasNext()) {
            const auto m = it.next();
            raw.insert(m.captured(1), m.captured(2).trimmed());
        }
    }

    QHash<QString, QString> c;
    auto take = [&](const QString &name, const QStringList &sources) {
        for (const auto &source : sources)
            if (QColor(raw.value(source)).isValid() && raw.value(source).startsWith('#')) {
                c.insert(name, QColor(raw.value(source)).name());
                return true;
            }
        return false;
    };

    take("accent", {"accent"}) || take("accent", {"color4"}) || (c.insert("accent", Fallback["accent"]), true);
    take("background", {"background"}) || (c.insert("background", Fallback["background"]), true);
    take("foreground", {"foreground"}) || (c.insert("foreground", Fallback["foreground"]), true);
    const QColor bg(c["background"]), fg(c["foreground"]);
    const QString mode = raw.value("mode");
    const bool dark = mode == "light" ? false : mode == "dark" ? true : luminance(bg) < .3;
    c.insert("mode", dark ? "dark" : "light");

    // Older themes (alacritty-style color0..color15) and partial ones still
    // get a full set, worked out from what they do say.
    const QColor shade(Qt::black);
    take("dark_background", {"dark_background"}) || (c.insert("dark_background", hex(mix(bg, shade, dark ? .22 : .05))), true);
    take("darker_background", {"darker_background"}) || (c.insert("darker_background", hex(mix(bg, shade, dark ? .42 : .1))), true);
    take("lighter_background", {"lighter_background"}) || (c.insert("lighter_background", hex(mix(bg, fg, .09))), true);
    take("bright_foreground", {"bright_foreground"})
        || (c.insert("bright_foreground", hex(mix(fg, dark ? QColor(Qt::white) : QColor(Qt::black), .45))), true);
    take("selection", {"selection", "selection_background"})
        || (c.insert("selection", hex(mix(bg, QColor(c["accent"]), .3))), true);

    const QList<std::pair<QString, int>> hues{{"red", 1}, {"green", 2}, {"yellow", 3}, {"blue", 4}, {"magenta", 5}, {"cyan", 6}};
    for (const auto &[name, n] : hues) {
        take(name, {name, QString("color%1").arg(n)}) || (c.insert(name, Fallback[name]), true);
        take("bright_" + name, {"bright_" + name, QString("color%1").arg(n + 8)}) || (c.insert("bright_" + name, c[name]), true);
    }
    take("orange", {"orange"}) || (c.insert("orange", hex(mix(QColor(c["red"]), QColor(c["yellow"]), .5))), true);

    // The window-border gradient, as Hyprland writes it:
    // "rgba(6f97bccc) rgba(b9c3cecc) 45deg".
    const QRegularExpression stop(R"re(rgba?\(\s*([0-9a-fA-F]{6})(?:[0-9a-fA-F]{2})?\s*\))re");
    QStringList stops;
    auto it = stop.globalMatch(raw.value("hyprland_active_border"));
    while (it.hasNext())
        stops << "#" + it.next().captured(1).toLower();
    c.insert("gradient", stops.join(' '));
    return c;
}

QString Theme::readAccent(const QString &path) {
    return readColors(path).value("accent");
}

// Black or white, whichever reads on the accent.
QString Theme::accentForeground() const {
    return onColor(QColor(m_accent));
}

QStringList Theme::palette() const {
    QStringList colors;
    for (const char *name : {"red", "orange", "yellow", "green", "cyan", "blue", "magenta"})
        colors << m_colors.value(name);
    return colors;
}

QColor Theme::vivid(const QColor &color) {
    float h, s, v, a;
    color.getHsvF(&h, &s, &v, &a);
    if (h < 0 || s < .06f)
        return QColor::fromHsvF(0, 0, 1);
    return QColor::fromHsvF(h, std::min(1.0f, std::sqrt(s) * 1.15f), 1);
}

QStringList Theme::ledColors(const QString &style, bool vividColors, int count) const {
    const QColor accent(m_accent);
    QList<QColor> leds(qMax(count, 0), accent);
    const int underglow = count - 2;

    // Blends along a list of stops, t from 0 to 1.
    auto along = [](const QList<QColor> &stops, double t) {
        if (stops.size() == 1)
            return stops.first();
        const double at = t * (stops.size() - 1);
        const int i = qMin(int(at), int(stops.size()) - 2);
        return mix(stops[i], stops[i + 1], at - i);
    };

    if (underglow > 0 && (style == "palette" || style == "gradient")) {
        QList<QColor> stops;
        if (style == "palette") {
            for (const auto &c : palette())
                stops << QColor(c);
        } else {
            for (const auto &c : m_gradient)
                stops << QColor(c);
            if (stops.size() < 2)
                stops = {accent, QColor(m_colors.value("magenta"))};
            leds[0] = stops.last();
            leds[1] = stops.first();
        }
        for (int i = 0; i < underglow; ++i)
            leds[2 + i] = along(stops, underglow == 1 ? 0 : double(i) / (underglow - 1));
    }

    QStringList out;
    for (const auto &c : leds)
        out << (vividColors ? vivid(c) : c).name();
    return out;
}

void Theme::reload() {
    refreshRounding();
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);

    // A theme switch replaces symlinks and files, so watch the parents too and
    // re-arm after every change. Watching the nearest existing ancestor means
    // installing Omarchy later works without restarting the app.
    QString ancestor = m_directory;
    while (!QFileInfo::exists(ancestor) && ancestor != "/")
        ancestor = QFileInfo(ancestor).absolutePath();
    QStringList candidates{ancestor, QFileInfo(ancestor).absolutePath(), m_directory,
                           m_directory + "/theme", m_directory + "/theme/colors.toml"};
    candidates.removeDuplicates();
    for (const auto &path : candidates)
        if (QFileInfo::exists(path))
            m_watcher.addPath(path);

    const auto colors = readColors(m_directory + "/theme/colors.toml");
    if (colors != m_colors) {
        m_colors = colors;
        m_accent = colors.value("accent");
        m_dark = colors.value("mode") != "light";
        m_gradient = colors.value("gradient").split(' ', Qt::SkipEmptyParts);
        emit changed();
        emit colorsChanged();
    }
}
