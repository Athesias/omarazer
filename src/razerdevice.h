#pragma once

#include <QColor>
#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>

struct DpiStage {
    quint16 x = 800;
    quint16 y = 800;
};
Q_DECLARE_METATYPE(DpiStage)
QDBusArgument &operator<<(QDBusArgument &argument, const DpiStage &stage);
const QDBusArgument &operator>>(const QDBusArgument &argument, DpiStage &stage);

// The mouse, as the OpenRazer daemon (org.razer on the session bus) exposes
// it. Everything the hardware can do without Synapse goes through here:
// DPI and its stages, polling rate, the three lighting zones and the 13 LED
// matrix, battery and sleep, and the scroll wheel modes.
class RazerDevice : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    Q_PROPERTY(QString problemDetail READ problemDetail NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString serial READ serial NOTIFY changed)
    Q_PROPERTY(QString firmware READ firmware NOTIFY changed)
    Q_PROPERTY(QString driverVersion READ driverVersion NOTIFY changed)
    Q_PROPERTY(bool wireless READ wireless NOTIFY changed)
    Q_PROPERTY(bool awake READ awake NOTIFY liveChanged)
    Q_PROPERTY(int battery READ battery NOTIFY liveChanged)
    Q_PROPERTY(bool charging READ charging NOTIFY liveChanged)
    Q_PROPERTY(int dpiX READ dpiX NOTIFY liveChanged)
    Q_PROPERTY(int dpiY READ dpiY NOTIFY liveChanged)
    Q_PROPERTY(int activeStage READ activeStage NOTIFY liveChanged)
    Q_PROPERTY(QVariantList stages READ stages NOTIFY liveChanged)
    Q_PROPERTY(int maxDpi READ maxDpi NOTIFY changed)
    Q_PROPERTY(int pollRate READ pollRate NOTIFY changed)
    Q_PROPERTY(int ledCount READ ledCount NOTIFY changed)

public:
    // service is the D-Bus name to talk to; tests pass one nobody owns.
    explicit RazerDevice(QObject *parent = nullptr, const QString &service = "org.razer");

    bool available() const { return !m_path.isEmpty(); }
    QString problem() const { return m_problem; }
    QString problemDetail() const { return m_problemDetail; }
    QString name() const { return m_name; }
    QString serial() const { return m_serial; }
    QString firmware() const { return m_firmware; }
    QString driverVersion() const { return m_driver; }
    bool wireless() const { return m_name.contains("Wireless"); }
    // A wireless mouse that has gone to sleep still has its dongle on the bus,
    // but answers every question with zeros.
    bool awake() const { return !m_path.isEmpty() && m_awake; }
    int battery() const { return m_battery; }
    bool charging() const { return m_charging; }
    int dpiX() const { return m_dpiX; }
    int dpiY() const { return m_dpiY; }
    int activeStage() const { return m_activeStage; }
    QVariantList stages() const;
    int maxDpi() const { return m_maxDpi; }
    int pollRate() const { return m_pollRate; }
    int ledCount() const { return m_ledCount; }

    // Settings the daemon can read back, for a first profile that matches
    // what the mouse is already doing.
    QJsonObject snapshot();


    bool setDpi(int x, int y);
    bool setDpiStages(const QList<DpiStage> &stages, int active);
    bool setPollRate(int hz);
    bool setIdleTime(int seconds);
    bool setLowBatteryThreshold(int percent);
    // 0 tactile, 1 free spin, as the mouse has it now (its scroll-mode
    // button changes it without telling anyone); -1 when it can't say.
    int scrollMode();
    bool setScrollMode(int mode);
    bool setScrollAcceleration(bool on);
    bool setSmartReel(bool on);
    // Driver mode hands the mouse's own buttons (the multi-function trigger,
    // DPI and scroll mode) to Linux instead of handling them in the mouse.
    bool setDriverMode(bool on);
    // zone is "underglow", "logo" or "wheel"; brightness 0-100.
    bool setBrightness(const QString &zone, double brightness);
    // zone is "all", "logo" or "wheel"; effect "static", "spectrum", "wave"
    // or "none". direction is 1 or 2 for a wave.
    bool setEffect(const QString &zone, const QString &effect, const QColor &color = {}, int direction = 1);
    // One color per LED, in matrix order.
    bool setMatrix(const QList<QColor> &colors);
    // A frame of an animation: the colors, and with show also the switch to
    // the custom effect, which only has to happen once.
    bool setFrame(const QList<QColor> &colors, bool show);

    QString lastError() const { return m_lastError; }

public slots:
    void refresh();
    void refreshLive();

signals:
    void changed();
    void liveChanged();
    void failed(const QString &message);
    // The mouse answered again after sleeping, or was turned back on.
    void woke();

private:
    QDBusMessage call(const QString &interface, const QString &method, const QVariantList &args = {});
    bool ok(const QDBusMessage &reply);
    void diagnose(const QString &dbusError);
    void setProblem(const QString &problem, const QString &detail = {});

    QString m_service;
    QString m_path;
    QString m_problem, m_problemDetail;
    QString m_name, m_serial, m_firmware, m_driver;
    bool m_awake = false;
    int m_battery = -1;
    bool m_charging = false;
    int m_dpiX = 0, m_dpiY = 0, m_activeStage = 1, m_maxDpi = 35000, m_pollRate = 0, m_ledCount = 13;
    QList<DpiStage> m_stages;
    QString m_lastError;
    QDBusServiceWatcher m_watcher;
};
