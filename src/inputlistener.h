#pragma once

#include <QList>
#include <QObject>
#include <QSocketNotifier>

// Reads the mouse's own event devices to learn which physical button was
// pressed. The device nodes belong to the openrazer group, which OpenRazer
// already requires, and input-remapper must be paused meanwhile because it
// grabs them while injecting.
class InputListener : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged)

public:
    explicit InputListener(const QString &sysInputDirectory = "/sys/class/input", QObject *parent = nullptr);
    ~InputListener() override;

    bool listening() const { return !m_files.isEmpty(); }
    // Returns an error message, or an empty string once listening.
    QString start();
    void stop();

signals:
    // "BTN_SIDE", "WHEEL_UP", "TILT_LEFT", ...
    void pressed(const QString &input);
    void listeningChanged();

private:
    void readFrom(int fd);

    QString m_sysInput;
    QList<int> m_files;
    QList<QSocketNotifier *> m_notifiers;
};
