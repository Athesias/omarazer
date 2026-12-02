#include "remapper.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

// Razer's USB ids for the Basilisk V3 Pro 35K: wired, wireless dongle, and
// the Phantom Green edition's pair.
static const QStringList BasiliskProducts{"00cc", "00cd", "00d6", "00d7"};

Remapper::Remapper(const QString &configDirectory, const QString &control, const QString &sysInputDirectory,
                   QObject *parent)
    : QObject(parent),
      m_configDirectory(!configDirectory.isEmpty() ? configDirectory
                        : QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/input-remapper-2"),
      m_control(!control.isEmpty() ? control : QStandardPaths::findExecutable("input-remapper-control")),
      m_sysInput(sysInputDirectory) {
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        QString output = QString::fromUtf8(m_process.readAllStandardError() + m_process.readAllStandardOutput());
        // input-remapper colors its log lines for terminals; keep the words.
        static const QRegularExpression ansi("\x1b\\[[0-9;]*m");
        output.remove(ansi);
        // Its last ERROR line says what went wrong; the rest is chatter.
        QStringList errors;
        for (const auto &line : output.split('\n'))
            if (line.startsWith("ERROR"))
                errors << line.mid(5).remove(QRegularExpression("^[:\\s]+"));
        if (!errors.isEmpty())
            output = errors.last();
        if (status != QProcess::NormalExit || code != 0)
            setState("error", output.trimmed().isEmpty() ? tr("input-remapper-control failed") : output.trimmed());
        else if (m_state == "applying")
            setState(m_hasMappings ? "active" : "stopped");
        if (!m_queued.isEmpty()) {
            const QStringList next = m_queued;
            m_queued.clear();
            run(next, false);
        }
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        if (m_process.state() == QProcess::NotRunning)
            setState("error", m_process.errorString());
    });
}

QString Remapper::deviceKey() const {
    QString shortest;
    const QDir dir(m_sysInput);
    for (const auto &entry : dir.entryList({"event*"}, QDir::Dirs | QDir::System | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(entry) + "/device";
        auto read = [](const QString &path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
        };
        if (read(base + "/id/vendor").toLower() != "1532" || !BasiliskProducts.contains(read(base + "/id/product").toLower()))
            continue;
        const QString name = read(base + "/name");
        if (!name.isEmpty() && (shortest.isEmpty() || name.size() < shortest.size()))
            shortest = name;
    }
    return shortest.isEmpty() ? QStringLiteral("Razer Razer Basilisk V3 Pro 35K") : shortest;
}

QString Remapper::presetPath() const {
    return m_configDirectory + "/presets/" + deviceKey() + "/" + PresetName + ".json";
}

bool Remapper::writePreset(const QJsonArray &mappings) {
    const QString path = presetPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(mappings).toJson());
    return file.commit();
}

bool Remapper::writeAutoload(bool enabled) {
    const QString path = m_configDirectory + "/config.json";
    QJsonObject config;
    QFile existing(path);
    if (existing.open(QIODevice::ReadOnly))
        config = QJsonDocument::fromJson(existing.readAll()).object();
    existing.close();
    // Without a version input-remapper would run its pre-2.0 migrations over
    // every preset; any 2.x version only gets bumped to its own.
    if (!config.contains("version"))
        config.insert("version", "2.0.0");
    QJsonObject autoload = config.value("autoload").toObject();
    const QString key = deviceKey();
    if (enabled)
        autoload.insert(key, PresetName);
    else if (autoload.value(key).toString() == PresetName)
        autoload.remove(key);
    config.insert("autoload", autoload);

    QDir().mkpath(m_configDirectory);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(config).toJson());
    return file.commit();
}

bool Remapper::apply(const QJsonArray &mappings, bool wait) {
    m_hasMappings = !mappings.isEmpty();
    if (!writePreset(mappings) || !writeAutoload(m_hasMappings)) {
        setState("error", tr("Could not write the input-remapper preset at %1").arg(presetPath()));
        return false;
    }
    if (!available()) {
        setState("error", tr("input-remapper is not installed, so buttons and macros can't be remapped."));
        return false;
    }
    setState("applying");
    if (m_hasMappings)
        run({"--command", "start", "--device", deviceKey(), "--preset", PresetName}, wait);
    else
        run({"--command", "stop", "--device", deviceKey()}, wait);
    return m_state != "error";
}

void Remapper::pause() {
    if (available() && m_hasMappings)
        run({"--command", "stop", "--device", deviceKey()}, false);
}

void Remapper::resume() {
    if (available() && m_hasMappings) {
        setState("applying");
        run({"--command", "start", "--device", deviceKey(), "--preset", PresetName}, false);
    }
}

void Remapper::run(const QStringList &arguments, bool wait) {
    // One command at a time: a start racing a stop would leave the wrong one
    // in effect, so the newest request waits for the running one.
    if (m_process.state() != QProcess::NotRunning) {
        if (!wait) {
            m_queued = arguments;
            return;
        }
        m_process.waitForFinished(5000);
    }
    m_process.start(m_control, arguments);
    if (wait) {
        m_process.waitForFinished(10000);
        QCoreApplication::processEvents();
    }
}

void Remapper::setState(const QString &state, const QString &error) {
    if (state == m_state && error == m_error)
        return;
    m_state = state;
    m_error = error;
    emit changed();
}
