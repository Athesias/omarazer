#pragma once

#include <QJsonArray>
#include <QObject>
#include <QProcess>

// Writes OmaRazer's button bindings as an input-remapper preset and asks the
// input-remapper service to inject it. input-remapper does the remapping
// itself (as root, through uinput), so bindings and macros keep working with
// OmaRazer closed, and its autoload brings them back at every login.
class Remapper : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)

public:
    static constexpr const char *PresetName = "OmaRazer";

    explicit Remapper(const QString &configDirectory = {}, const QString &control = {},
                      const QString &sysInputDirectory = "/sys/class/input", QObject *parent = nullptr);

    // "idle", "applying", "active", "stopped" or "error".
    QString state() const { return m_state; }
    QString error() const { return m_error; }
    bool available() const { return !m_control.isEmpty(); }

    // input-remapper names a device group after the shortest name among its
    // event devices: "Razer Razer Basilisk V3 Pro 35K".
    QString deviceKey() const;
    QString presetPath() const;

    // Writes the preset and autoload entry, then starts (or, with no
    // mappings, stops) injection. With wait, blocks until the service answers.
    bool apply(const QJsonArray &mappings, bool wait = false);
    // Pauses injection so the raw mouse events are readable, for learning a
    // button; resume() puts the preset back.
    void pause();
    void resume();

signals:
    void changed();

private:
    bool writePreset(const QJsonArray &mappings);
    bool writeAutoload(bool enabled);
    void run(const QStringList &arguments, bool wait);
    void setState(const QString &state, const QString &error = {});

    QString m_configDirectory;
    QString m_control;
    QString m_sysInput;
    QString m_state = "idle";
    QString m_error;
    bool m_hasMappings = false;
    QProcess m_process;
    QStringList m_queued;
};
