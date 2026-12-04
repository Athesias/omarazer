#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QTimer>

class RazerDevice;

// Plays an animated spectrum or wave (see cycle.h) on the mouse by sending
// it one frame of LED colors after another. A frame takes about 40 ms to
// reach a wireless mouse, so it aims for 20 a second, skips frames that
// look the same as the last, and waits quietly while the mouse sleeps.
class Animator : public QObject {
    Q_OBJECT
public:
    explicit Animator(RazerDevice *device, QObject *parent = nullptr);

    // Starts, or switches to new colors without restarting the cycle.
    void play(const QJsonObject &lighting);
    void stop();
    // Holds the frames back while something else lights the mouse (the
    // window identifying an LED).
    void hold(bool on);
    bool playing() const { return m_playing; }
    // The mouse forgets driver mode when it sleeps; this puts it back each
    // time it wakes, so taken-over buttons keep working with OmaRazer closed.
    void keepDriverMode(bool on);
    bool keepingDriverMode() const { return m_driverMode; }
    // How long one frame waits for the next.
    static constexpr int FrameMs = 50;
    // How often a paused animation checks whether an alert is over.
    static constexpr int AlertCheckMs = 250;

private:
    void tick();
    void schedule(int ms);
    void watch();

    RazerDevice *m_device;
    QJsonObject m_lighting;
    bool m_playing = false, m_held = false, m_show = true, m_driverMode = false;
    QTimer m_timer, m_live;
    QElapsedTimer m_clock, m_lastShow;
    QList<QColor> m_last;
};

// `omarazer service`: the background process that runs the animator and
// keeps driver mode on, controlled over the session bus so the window and
// the command line can start, change, hold and stop it. It exits once it has
// neither to do.
class LightingService : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "dev.omarazer.Lighting")
public:
    static constexpr const char *Name = "dev.omarazer.Lighting";
    static constexpr const char *Path = "/dev/omarazer/Lighting";

    explicit LightingService(Animator *animator, QObject *parent = nullptr);

public slots:
    Q_SCRIPTABLE void Play(const QString &lighting);
    // Stops before replying, so no frame lands after the caller's own
    // lighting; then the service exits unless it's keeping driver mode.
    Q_SCRIPTABLE void Stop();
    Q_SCRIPTABLE void Hold(bool on);
    Q_SCRIPTABLE void KeepDriverMode(bool on);

private:
    void quitIfIdle();
    Animator *m_animator;
};

// Runs the service until it's stopped. lighting is the JSON to play and
// driverMode whether to keep driver mode on; with lighting empty, both come
// from the active profile in the config.
int runLightingService(const QString &lighting, bool driverMode = false);
