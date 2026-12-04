#include "lightingservice.h"

#include "alert.h"
#include "cycle.h"
#include "razerdevice.h"
#include "store.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QJsonDocument>
#include <QTextStream>

Animator::Animator(RazerDevice *device, QObject *parent) : QObject(parent), m_device(device) {
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Animator::tick);
    // Sleep only shows when asked about, and the daemon may restart.
    m_live.setInterval(3000);
    connect(&m_live, &QTimer::timeout, this, [this] {
        m_device->available() ? m_device->refreshLive() : m_device->refresh();
    });
    connect(m_device, &RazerDevice::woke, this, [this] {
        if (m_driverMode)
            m_device->setDriverMode(true);
        m_show = true;
        if (m_playing)
            schedule(0);
    });
}

void Animator::watch() {
    if (!m_playing && !m_driverMode)
        m_live.stop();
    else if (!m_live.isActive())
        m_live.start();
}

void Animator::keepDriverMode(bool on) {
    m_driverMode = on;
    if (on && m_device->awake())
        m_device->setDriverMode(true);
    watch();
}

void Animator::play(const QJsonObject &lighting) {
    m_lighting = lighting;
    if (!m_playing) {
        m_playing = true;
        m_show = true;
        m_last.clear();
        m_clock.start();
        watch();
    }
    schedule(0);
}

void Animator::stop() {
    m_playing = false;
    m_timer.stop();
    watch();
}

void Animator::hold(bool on) {
    m_held = on;
    if (!on && m_playing) {
        m_show = true;
        m_last.clear();
        schedule(0);
    }
}

void Animator::schedule(int ms) {
    if (m_playing && !m_held)
        m_timer.start(qMax(0, ms));
}

void Animator::tick() {
    if (!m_playing || m_held)
        return;
    // An alert has the mouse (alert.h): look again shortly, and show the
    // animation afresh once it's gone.
    if (Alert::color().isValid()) {
        m_show = true;
        m_last.clear();
        schedule(AlertCheckMs);
        return;
    }
    if (!m_device->awake()) {
        // The live timer notices when it wakes.
        m_show = true;
        return;
    }
    QElapsedTimer took;
    took.start();
    const QList<QColor> frame = Cycle::frame(m_lighting, m_clock.elapsed() / 1000.0, m_device->ledCount());
    // The custom effect only has to be switched on once, but something else
    // (Synapse-like tools, the mouse waking) may switch it off; say it again
    // every few seconds.
    const bool show = m_show || !m_lastShow.isValid() || m_lastShow.elapsed() > 5000;
    if (frame != m_last || show) {
        if (m_device->setFrame(frame, show)) {
            m_last = frame;
            if (show) {
                m_show = false;
                m_lastShow.start();
            }
        } else {
            m_show = true;
            m_device->refreshLive();
        }
    }
    schedule(FrameMs - int(took.elapsed()));
}

LightingService::LightingService(Animator *animator, QObject *parent) : QObject(parent), m_animator(animator) {}

void LightingService::Play(const QString &lighting) {
    const QJsonObject l = QJsonDocument::fromJson(lighting.toUtf8()).object();
    if (Cycle::animated(l))
        m_animator->play(l);
    else
        Stop();
}

void LightingService::Stop() {
    m_animator->stop();
    quitIfIdle();
}

void LightingService::Hold(bool on) {
    m_animator->hold(on);
}

void LightingService::KeepDriverMode(bool on) {
    m_animator->keepDriverMode(on);
    quitIfIdle();
}

void LightingService::quitIfIdle() {
    // Quit once the reply is out, unless new work came in meanwhile.
    QTimer::singleShot(200, this, [this] {
        if (!m_animator->playing() && !m_animator->keepingDriverMode())
            qApp->quit();
    });
}

static QJsonObject activeProfile() {
    const QJsonObject doc = Store::load(Store::defaultPath());
    const QJsonObject profiles = doc.value("profiles").toObject();
    QJsonObject profile = profiles.value(doc.value("activeProfile").toString()).toObject();
    if (profile.isEmpty() && !profiles.isEmpty())
        profile = profiles.begin().value().toObject();
    return Store::normalized(profile);
}

int runLightingService(const QString &lighting, bool driverMode) {
    QTextStream err(stderr);
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        err << "omarazer: no session bus\n";
        return 1;
    }
    // Already running: hand it the work instead.
    if (bus.interface()->isServiceRegistered(LightingService::Name)) {
        if (!lighting.isEmpty()) {
            auto keep = QDBusMessage::createMethodCall(LightingService::Name, LightingService::Path,
                                                       LightingService::Name, "KeepDriverMode");
            keep << driverMode;
            bus.call(keep);
            auto play = QDBusMessage::createMethodCall(LightingService::Name, LightingService::Path,
                                                       LightingService::Name, "Play");
            play << lighting;
            bus.call(play);
        }
        return 0;
    }

    QJsonObject l;
    if (lighting.isEmpty()) {
        const QJsonObject profile = activeProfile();
        l = profile.value("lighting").toObject();
        driverMode = profile.value("takeOverButtons").toBool();
    } else {
        l = QJsonDocument::fromJson(lighting.toUtf8()).object();
    }
    if (!Cycle::animated(l) && !driverMode)
        return 0;

    RazerDevice device;
    device.refresh();
    Animator animator(&device);
    LightingService service(&animator);
    bus.registerObject(LightingService::Path, &service, QDBusConnection::ExportScriptableSlots);
    if (!bus.registerService(LightingService::Name))
        return 0;
    animator.keepDriverMode(driverMode);
    if (Cycle::animated(l))
        animator.play(l);
    return qApp->exec();
}
