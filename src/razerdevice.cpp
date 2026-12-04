#include "razerdevice.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>

#include <grp.h>
#include <pwd.h>
#include <unistd.h>

QDBusArgument &operator<<(QDBusArgument &argument, const DpiStage &stage) {
    argument.beginStructure();
    argument << stage.x << stage.y;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, DpiStage &stage) {
    argument.beginStructure();
    argument >> stage.x >> stage.y;
    argument.endStructure();
    return argument;
}

RazerDevice::RazerDevice(QObject *parent, const QString &service) : QObject(parent), m_service(service) {
    qDBusRegisterMetaType<DpiStage>();
    qDBusRegisterMetaType<QList<DpiStage>>();

    auto bus = QDBusConnection::sessionBus();
    m_watcher.setConnection(bus);
    m_watcher.addWatchedService(m_service);
    m_watcher.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] { refresh(); });
    bus.connect(m_service, "/org/razer", "razer.devices", "device_added", this, SLOT(refresh()));
    bus.connect(m_service, "/org/razer", "razer.devices", "device_removed", this, SLOT(refresh()));
}

QDBusMessage RazerDevice::call(const QString &interface, const QString &method, const QVariantList &args) {
    auto message = QDBusMessage::createMethodCall(m_service, m_path.isEmpty() ? "/org/razer" : m_path, interface, method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 4000);
}

bool RazerDevice::ok(const QDBusMessage &reply) {
    if (reply.type() != QDBusMessage::ErrorMessage)
        return true;
    m_lastError = reply.errorMessage();
    emit failed(m_lastError);
    return false;
}

// The daemon refuses to start, or starts and sees nothing, for a handful of
// reasons a user can fix. Name the one that applies rather than "no device".
void RazerDevice::diagnose(const QString &dbusError) {
    if (QStandardPaths::findExecutable("openrazer-daemon").isEmpty()) {
        setProblem(tr("OpenRazer isn't installed"),
                   tr("Install it with: omarchy pkg add openrazer-daemon openrazer-driver-dkms"));
        return;
    }
    if (const group *g = getgrnam("openrazer")) {
        const gid_t wanted = g->gr_gid;
        gid_t groups[256];
        const int count = getgroups(256, groups);
        bool active = getgid() == wanted;
        for (int i = 0; i < count; ++i)
            active = active || groups[i] == wanted;
        bool listed = false;
        if (const passwd *pw = getpwuid(getuid()))
            for (char **member = g->gr_mem; member && *member; ++member)
                listed = listed || QString::fromLocal8Bit(*member) == QString::fromLocal8Bit(pw->pw_name);
        if (!active && listed) {
            setProblem(tr("Log out and back in to finish setting up OpenRazer"),
                       tr("You were added to the openrazer group, which takes effect at the next login."));
            return;
        }
        if (!active) {
            setProblem(tr("Your user isn't in the openrazer group"),
                       tr("Run: sudo gpasswd -a $USER openrazer, then log out and back in."));
            return;
        }
    }
    if (!QDir("/sys/bus/hid/drivers/razermouse").exists()) {
        setProblem(tr("The OpenRazer driver isn't loaded"),
                   tr("Reboot after installing openrazer-driver-dkms, or run: sudo modprobe razermouse"));
        return;
    }
    if (!dbusError.isEmpty()) {
        setProblem(tr("The OpenRazer daemon isn't running"),
                   tr("%1. Try: systemctl --user restart openrazer-daemon").arg(dbusError));
        return;
    }
    setProblem(tr("No Razer mouse found"), tr("Turn the mouse on, or plug in its cable or wireless dongle."));
}

void RazerDevice::setProblem(const QString &problem, const QString &detail) {
    m_problem = problem;
    m_problemDetail = detail;
}

void RazerDevice::refresh() {
    m_path.clear();
    m_awake = false;
    m_problem.clear();
    m_problemDetail.clear();

    const auto listing = call("razer.devices", "getDevices");
    if (listing.type() == QDBusMessage::ErrorMessage) {
        diagnose(listing.errorMessage());
        emit changed();
        emit liveChanged();
        return;
    }

    // Prefer the Basilisk V3 Pro 35K; any other mouse the daemon knows
    // still gets the controls it supports.
    QString chosen, fallback;
    for (const auto &serial : listing.arguments().value(0).toStringList()) {
        m_path = "/org/razer/device/" + serial;
        const auto type = call("razer.device.misc", "getDeviceType");
        const auto ids = call("razer.device.misc", "getVidPid");
        m_path.clear();
        if (type.arguments().value(0).toString() != "mouse")
            continue;
        const auto vidpid = qdbus_cast<QList<int>>(ids.arguments().value(0));
        if (vidpid.size() == 2 && vidpid[0] == 0x1532 && QList<int>{0x00CC, 0x00CD, 0x00D6, 0x00D7}.contains(vidpid[1]))
            chosen = serial;
        else if (fallback.isEmpty())
            fallback = serial;
    }
    if (chosen.isEmpty())
        chosen = fallback;
    if (chosen.isEmpty()) {
        diagnose({});
        emit changed();
        emit liveChanged();
        return;
    }

    m_path = "/org/razer/device/" + chosen;
    m_serial = chosen;
    m_awake = false;
    m_stages.clear();
    m_name = call("razer.device.misc", "getDeviceName").arguments().value(0).toString();
    m_firmware = call("razer.device.misc", "getFirmware").arguments().value(0).toString();
    m_driver = call("razer.device.misc", "getDriverVersion").arguments().value(0).toString();
    m_maxDpi = call("razer.device.dpi", "maxDPI").arguments().value(0).toInt();
    if (m_maxDpi <= 0)
        m_maxDpi = 35000;
    m_pollRate = call("razer.device.misc", "getPollRate").arguments().value(0).toInt();
    const auto dims = qdbus_cast<QList<int>>(call("razer.device.misc", "getMatrixDimensions").arguments().value(0));
    m_ledCount = dims.size() == 2 && dims[1] > 0 ? dims[1] : 13;
    emit changed();
    refreshLive();
}

void RazerDevice::refreshLive() {
    if (m_path.isEmpty())
        return;
    // Asleep, the mouse reports no DPI stages at all; that is the cheapest
    // question that tells sleep from a real answer.
    const auto reply = call("razer.device.dpi", "getDPIStages");
    QList<DpiStage> stages;
    uchar active = 1;
    if (reply.type() != QDBusMessage::ErrorMessage && !reply.arguments().isEmpty()) {
        const QDBusArgument argument = reply.arguments().value(0).value<QDBusArgument>();
        argument.beginStructure();
        argument >> active >> stages;
        argument.endStructure();
    }
    const bool awake = !stages.isEmpty();
    if (!awake) {
        if (m_awake) {
            m_awake = false;
            emit liveChanged();
        }
        return;
    }
    m_stages = stages;
    m_activeStage = active;
    if (!m_awake) {
        m_awake = true;
        m_firmware = call("razer.device.misc", "getFirmware").arguments().value(0).toString();
        m_pollRate = call("razer.device.misc", "getPollRate").arguments().value(0).toInt();
        emit changed();
        emit woke();
    }
    const auto battery = call("razer.device.power", "getBattery");
    // A wireless mouse that is asleep or off reports nothing useful; keep the
    // last reading rather than claiming an empty battery.
    if (battery.type() != QDBusMessage::ErrorMessage) {
        const double level = battery.arguments().value(0).toDouble();
        if (level > 0)
            m_battery = qRound(level);
    }
    m_charging = call("razer.device.power", "isCharging").arguments().value(0).toBool();
    const auto dpi = qdbus_cast<QList<int>>(call("razer.device.dpi", "getDPI").arguments().value(0));
    if (dpi.size() == 2) {
        m_dpiX = dpi[0];
        m_dpiY = dpi[1];
    }
    emit liveChanged();
}

QVariantList RazerDevice::stages() const {
    QVariantList list;
    for (const auto &s : m_stages)
        list << QVariantMap{{"x", s.x}, {"y", s.y}};
    return list;
}

QJsonObject RazerDevice::snapshot() {
    QJsonArray stages;
    for (const auto &s : m_stages)
        stages.append(QJsonObject{{"x", s.x}, {"y", s.y}});
    auto number = [this](const char *iface, const char *method, double fallback) {
        const auto r = call(iface, method);
        return r.type() == QDBusMessage::ErrorMessage ? fallback : r.arguments().value(0).toDouble();
    };
    auto flag = [this](const char *iface, const char *method) {
        return call(iface, method).arguments().value(0).toBool();
    };
    const QString effect = call("razer.device.lighting.chroma", "getEffect").arguments().value(0).toString();
    const QByteArray colors = call("razer.device.lighting.chroma", "getEffectColors").arguments().value(0).toByteArray();
    const QString color = colors.size() >= 3
        ? QColor(uchar(colors[0]), uchar(colors[1]), uchar(colors[2])).name() : QString("#44d17a");
    const int threshold = int(number("razer.device.power", "getLowBatteryThreshold", 10));
    return QJsonObject{
        {"dpi", QJsonObject{{"stages", stages}, {"active", m_activeStage}, {"linked", true}}},
        {"pollRate", m_pollRate > 0 ? m_pollRate : 1000},
        {"lighting", QJsonObject{
            {"mode", effect == "static" ? "static" : effect == "wave" ? "wave" : effect == "none" ? "off" : "spectrum"},
            {"color", color},
            {"brightness", number("razer.device.lighting.brightness", "getBrightness", 75)},
            {"logoBrightness", number("razer.device.lighting.logo", "getLogoBrightness", 75)},
            {"wheelBrightness", number("razer.device.lighting.scroll", "getScrollBrightness", 75)},
        }},
        {"scroll", QJsonObject{
            {"mode", int(number("razer.device.scroll", "getScrollMode", 0))},
            {"acceleration", flag("razer.device.scroll", "getScrollAcceleration")},
            {"smartReel", flag("razer.device.scroll", "getScrollSmartReel")},
        }},
        {"power", QJsonObject{
            {"idle", int(number("razer.device.power", "getIdleTime", 300))},
            {"lowBattery", threshold >= 5 ? threshold : 10},
        }},
        {"buttons", QJsonObject{}},
    };
}

bool RazerDevice::setDpi(int x, int y) {
    return ok(call("razer.device.dpi", "setDPI", {QVariant::fromValue(quint16(x)), QVariant::fromValue(quint16(y))}));
}

bool RazerDevice::setDpiStages(const QList<DpiStage> &stages, int active) {
    if (stages.isEmpty())
        return false;
    const uchar index = uchar(qBound(1, active, int(stages.size())));
    const bool done = ok(call("razer.device.dpi", "setDPIStages", {QVariant::fromValue(index), QVariant::fromValue(stages)}));
    if (done) {
        m_stages = stages;
        m_activeStage = index;
        m_dpiX = stages[index - 1].x;
        m_dpiY = stages[index - 1].y;
        emit liveChanged();
    }
    return done;
}

bool RazerDevice::setPollRate(int hz) {
    const bool done = ok(call("razer.device.misc", "setPollRate", {QVariant::fromValue(quint16(hz))}));
    if (done && hz != m_pollRate) {
        m_pollRate = hz;
        emit changed();
    }
    return done;
}

bool RazerDevice::setIdleTime(int seconds) {
    return ok(call("razer.device.power", "setIdleTime", {QVariant::fromValue(quint16(qBound(60, seconds, 900)))}));
}

bool RazerDevice::setLowBatteryThreshold(int percent) {
    return ok(call("razer.device.power", "setLowBatteryThreshold", {QVariant::fromValue(uchar(qBound(5, percent, 25)))}));
}

bool RazerDevice::setDriverMode(bool on) {
    return ok(call("razer.device.misc", "setDeviceMode",
                   {QVariant::fromValue(uchar(on ? 0x03 : 0x00)), QVariant::fromValue(uchar(0x00))}));
}

int RazerDevice::scrollMode() {
    const QDBusMessage reply = call("razer.device.scroll", "getScrollMode");
    if (reply.type() == QDBusMessage::ErrorMessage || reply.arguments().isEmpty())
        return -1;
    return reply.arguments().value(0).toInt();
}

bool RazerDevice::setScrollMode(int mode) {
    return ok(call("razer.device.scroll", "setScrollMode", {QVariant::fromValue(uchar(mode))}));
}

bool RazerDevice::setScrollAcceleration(bool on) {
    return ok(call("razer.device.scroll", "setScrollAcceleration", {on}));
}

bool RazerDevice::setSmartReel(bool on) {
    return ok(call("razer.device.scroll", "setScrollSmartReel", {on}));
}

bool RazerDevice::setBrightness(const QString &zone, double brightness) {
    const double value = qBound(0.0, brightness, 100.0);
    if (zone == "logo")
        return ok(call("razer.device.lighting.logo", "setLogoBrightness", {value}));
    if (zone == "wheel")
        return ok(call("razer.device.lighting.scroll", "setScrollBrightness", {value}));
    return ok(call("razer.device.lighting.brightness", "setBrightness", {value}));
}

bool RazerDevice::setEffect(const QString &zone, const QString &effect, const QColor &color, int direction) {
    const QString iface = zone == "logo" ? "razer.device.lighting.logo"
                        : zone == "wheel" ? "razer.device.lighting.scroll" : "razer.device.lighting.chroma";
    const QString prefix = zone == "logo" ? "setLogo" : zone == "wheel" ? "setScroll" : "set";
    if (effect == "static")
        return ok(call(iface, prefix + "Static", {QVariant::fromValue(uchar(color.red())),
                                                  QVariant::fromValue(uchar(color.green())),
                                                  QVariant::fromValue(uchar(color.blue()))}));
    if (effect == "wave")
        return ok(call(iface, prefix + "Wave", {direction == 2 ? 2 : 1}));
    if (effect == "spectrum")
        return ok(call(iface, prefix + "Spectrum"));
    return ok(call(iface, prefix + "None"));
}

bool RazerDevice::setMatrix(const QList<QColor> &colors) {
    return setFrame(colors, true);
}

bool RazerDevice::setFrame(const QList<QColor> &colors, bool show) {
    // setKeyRow takes [row, first column, last column, r, g, b, ...].
    QByteArray payload;
    payload.append(char(0)).append(char(0)).append(char(m_ledCount - 1));
    for (int i = 0; i < m_ledCount; ++i) {
        const QColor c = i < colors.size() ? colors[i] : QColor(Qt::black);
        payload.append(char(c.red())).append(char(c.green())).append(char(c.blue()));
    }
    return ok(call("razer.device.lighting.chroma", "setKeyRow", {payload}))
        && (!show || ok(call("razer.device.lighting.chroma", "setCustom")));
}
