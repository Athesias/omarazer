#include "backend.h"

#include "keycodes.h"
#include "macros.h"
#include "store.h"
#include "theme.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUuid>

// The mouse's 13 LEDs in matrix order: the scroll wheel, the logo, then the
// underglow strip around the base.
static constexpr int WheelLed = 0;
static constexpr int LogoLed = 1;

Backend::Backend(Theme *theme, const QString &configPath, QObject *parent, RazerDevice *device, Remapper *remapper)
    : QObject(parent),
      m_theme(theme),
      m_path(configPath.isEmpty() ? Store::defaultPath() : configPath),
      m_device(device ? device : new RazerDevice(this)),
      m_remapper(remapper ? remapper : new Remapper({}, {}, "/sys/class/input", this)) {
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(250);
    connect(&m_saveTimer, &QTimer::timeout, this, [this] { Store::save(m_path, m_doc); });

    m_device->refresh();
    load();

    // The mouse comes and goes (asleep, dongle unplugged, daemon restarted);
    // whenever it answers again, give it the active profile.
    connect(m_device, &RazerDevice::woke, this, &Backend::deviceWoke);
    connect(m_device, &RazerDevice::liveChanged, this, &Backend::syncFromDevice);
    m_liveTimer.setInterval(3000);
    connect(&m_liveTimer, &QTimer::timeout, m_device, &RazerDevice::refreshLive);
    m_liveTimer.start();

    if (m_theme)
        connect(m_theme, &Theme::changed, this, [this] {
            if (Store::get(m_profile, "lighting.mode").toString() == "accent")
                applyLighting();
        });

    connect(&m_listener, &InputListener::pressed, this, &Backend::learned);
    connect(&m_listener, &InputListener::listeningChanged, this, &Backend::learningChanged);
    // `omarazer dpi next` or a theme hook may change the config while the
    // window is open; pick their changes up rather than overwrite them.
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(150);
    connect(&m_fileWatcher, &QFileSystemWatcher::fileChanged, this, [this] { m_reloadTimer.start(); });
    connect(&m_fileWatcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_reloadTimer.start(); });
    connect(&m_reloadTimer, &QTimer::timeout, this, [this] {
        watchFile();
        if (m_saveTimer.isActive())
            return;
        const QJsonObject disk = Store::load(m_path);
        if (!disk.value("profiles").toObject().isEmpty() && disk != m_doc)
            restore(disk);
    });
    watchFile();
    m_lastCommit.start();
}

void Backend::watchFile() {
    const auto paths = m_fileWatcher.files() + m_fileWatcher.directories();
    if (!paths.isEmpty())
        m_fileWatcher.removePaths(paths);
    // Saves replace the file, so watch the directory too and re-arm.
    m_fileWatcher.addPath(QFileInfo(m_path).absolutePath());
    if (QFile::exists(m_path))
        m_fileWatcher.addPath(m_path);
}

Backend::~Backend() {
    m_listener.stop();
    if (m_saveTimer.isActive())
        Store::save(m_path, m_doc);
}

void Backend::load() {
    bool found = false;
    m_doc = Store::load(m_path, &found);
    if (m_doc.value("profiles").toObject().isEmpty()) {
        // The first profile is whatever the mouse is doing now, so opening
        // OmaRazer for the first time changes nothing.
        // Asleep, the mouse can't say what its DPI stages are; take them the
        // first time it wakes.
        const QJsonObject first = m_device->awake() ? m_device->snapshot() : Store::defaultProfile();
        m_doc = QJsonObject{
            {"pendingSnapshot", !m_device->awake()},
            {"version", 1},
            {"activeProfile", "Default"},
            {"profileOrder", QJsonArray{"Default"}},
            {"profiles", QJsonObject{{"Default", Store::normalized(first, m_device->maxDpi(), m_device->ledCount())}}},
            {"macros", m_doc.value("macros").toArray()},
        };
        Store::save(m_path, m_doc);
    }
    if (!m_doc.value("profiles").toObject().contains(activeProfile()))
        m_doc.insert("activeProfile", m_doc.value("profiles").toObject().begin().key());
    m_profile = activeProfileFrom(m_doc);
    // Created while the mouse slept, and it's awake now: read its stages.
    takePendingSnapshot();
}

void Backend::deviceWoke() {
    takePendingSnapshot();
    applyDevice();
}

void Backend::takePendingSnapshot() {
    if (m_doc.value("pendingSnapshot").toBool() && m_device->awake()) {
        const QJsonObject snapshot = m_device->snapshot();
        QJsonObject profiles = m_doc.value("profiles").toObject();
        QJsonObject first = profiles.value(activeProfile()).toObject();
        first.insert("dpi", snapshot.value("dpi"));
        profiles.insert(activeProfile(), first);
        m_doc.insert("profiles", profiles);
        m_doc.remove("pendingSnapshot");
        m_profile = activeProfileFrom(m_doc);
        m_saveTimer.start();
        emit profileChanged();
    }
}

bool Backend::applyDevice() {
    bool done = m_device->awake();
    if (done)
        for (const char *section : {"dpi", "pollRate", "lighting", "scroll", "power"})
            done = applySection(section) && done;
    return done;
}

QJsonObject Backend::activeProfileFrom(const QJsonObject &doc) const {
    const QJsonObject raw = doc.value("profiles").toObject().value(doc.value("activeProfile").toString()).toObject();
    return Store::normalized(raw, m_device->maxDpi(), m_device->ledCount());
}

QStringList Backend::profiles() const {
    QStringList names;
    const QJsonObject all = m_doc.value("profiles").toObject();
    for (const auto &n : m_doc.value("profileOrder").toArray())
        if (all.contains(n.toString()) && !names.contains(n.toString()))
            names << n.toString();
    for (const auto &n : all.keys())
        if (!names.contains(n))
            names << n;
    return names;
}

void Backend::commit(const QJsonObject &doc, const QString &coalesceKey) {
    // A slider drag or color wheel sends dozens of changes to one setting;
    // they become a single undo step.
    const bool coalesce = !coalesceKey.isEmpty() && coalesceKey == m_lastCoalesceKey && m_lastCommit.elapsed() < 1500;
    if (!coalesce) {
        m_undo.append(m_doc);
        if (m_undo.size() > 200)
            m_undo.removeFirst();
    }
    m_redo.clear();
    m_lastCoalesceKey = coalesceKey;
    m_lastCommit.restart();
    restore(doc);
    emit historyChanged();
}

void Backend::restore(const QJsonObject &doc) {
    const QJsonObject before = m_profile;
    const QJsonArray macrosBefore = m_doc.value("macros").toArray();
    m_doc = doc;
    m_profile = activeProfileFrom(m_doc);
    applyDifferences(before, m_profile, macrosBefore);
    m_saveTimer.start();
    emit profileChanged();
}

void Backend::undo() {
    if (m_undo.isEmpty())
        return;
    m_redo.append(m_doc);
    m_lastCoalesceKey.clear();
    restore(m_undo.takeLast());
    emit historyChanged();
}

void Backend::redo() {
    if (m_redo.isEmpty())
        return;
    m_undo.append(m_doc);
    m_lastCoalesceKey.clear();
    restore(m_redo.takeLast());
    emit historyChanged();
}

void Backend::applyDifferences(const QJsonObject &before, const QJsonObject &after, const QJsonArray &macrosBefore) {
    for (const char *section : {"dpi", "pollRate", "lighting", "scroll", "power"})
        if (before.value(section) != after.value(section))
            applySection(section);
    if (before.value("buttons") != after.value("buttons") || macrosBefore != m_doc.value("macros").toArray())
        applyButtons();
}

bool Backend::applyAll(bool wait) {
    const bool done = applyDevice();
    return applyButtons(wait) && done;
}

bool Backend::applySection(const QString &section) {
    if (!m_device->awake())
        return false;
    if (section == "dpi") {
        const QJsonObject dpi = m_profile.value("dpi").toObject();
        QList<DpiStage> stages;
        for (const auto &s : dpi.value("stages").toArray())
            stages.append(DpiStage{quint16(s.toObject().value("x").toInt()), quint16(s.toObject().value("y").toInt())});
        return m_device->setDpiStages(stages, dpi.value("active").toInt(1));
    }
    if (section == "pollRate")
        return m_device->setPollRate(m_profile.value("pollRate").toInt(1000));
    if (section == "lighting")
        return applyLighting();
    if (section == "scroll") {
        const QJsonObject scroll = m_profile.value("scroll").toObject();
        bool done = m_device->setScrollMode(scroll.value("mode").toInt());
        done = m_device->setScrollAcceleration(scroll.value("acceleration").toBool()) && done;
        return m_device->setSmartReel(scroll.value("smartReel").toBool()) && done;
    }
    if (section == "power") {
        const QJsonObject power = m_profile.value("power").toObject();
        bool done = m_device->setIdleTime(power.value("idle").toInt(300));
        return m_device->setLowBatteryThreshold(power.value("lowBattery").toInt(10)) && done;
    }
    return true;
}

QColor Backend::accent() const {
    return QColor(m_theme ? m_theme->accent() : QString("#FFD60A"));
}

bool Backend::applyLighting() {
    if (!m_device->awake())
        return false;
    m_identifying = false;
    const QJsonObject l = m_profile.value("lighting").toObject();
    const QString mode = l.value("mode").toString();
    // The underglow follows the device-wide brightness; the logo and the
    // wheel each have their own.
    bool done = m_device->setBrightness("underglow", l.value("brightness").toDouble());
    done = m_device->setBrightness("logo", l.value("logoBrightness").toDouble()) && done;
    done = m_device->setBrightness("wheel", l.value("wheelBrightness").toDouble()) && done;

    if (mode == "static" || mode == "accent")
        return m_device->setEffect("all", "static", mode == "accent" ? accent() : QColor(l.value("color").toString())) && done;
    if (mode == "spectrum")
        return m_device->setEffect("all", "spectrum") && done;
    if (mode == "wave")
        return m_device->setEffect("all", "wave", {}, l.value("waveDirection").toInt(1)) && done;
    if (mode == "off")
        return m_device->setEffect("all", "none") && done;

    QList<QColor> colors;
    if (mode == "zones") {
        const QJsonObject zones = l.value("zones").toObject();
        for (int i = 0; i < m_device->ledCount(); ++i)
            colors << QColor(zones.value(i == WheelLed ? "wheel" : i == LogoLed ? "logo" : "underglow").toString());
    } else {
        for (const auto &c : l.value("leds").toArray())
            colors << QColor(c.toString());
    }
    return m_device->setMatrix(colors) && done;
}

void Backend::identifyLed(int index) {
    if (!m_device->awake())
        return;
    QList<QColor> colors;
    for (int i = 0; i < m_device->ledCount(); ++i)
        colors << (i == index ? QColor(Qt::white) : QColor(Qt::black));
    m_identifying = m_device->setMatrix(colors);
}

void Backend::endIdentify() {
    if (m_identifying)
        applyLighting();
}

bool Backend::applyButtons(bool wait) {
    return m_remapper->apply(Macros::preset(m_profile.value("buttons").toObject(), m_doc.value("macros").toArray()), wait);
}

void Backend::syncFromDevice() {
    // The DPI button on the mouse changes stage by itself; keep the profile
    // in step so the app shows (and later restores) the stage in use.
    if (!m_device->awake())
        return;
    const QJsonObject dpi = m_profile.value("dpi").toObject();
    const int stage = m_device->activeStage();
    if (stage < 1 || stage == dpi.value("active").toInt() || stage > dpi.value("stages").toArray().size())
        return;
    QJsonObject profiles = m_doc.value("profiles").toObject();
    profiles.insert(activeProfile(), Store::set(m_profile, "dpi.active", stage));
    m_doc.insert("profiles", profiles);
    m_profile = activeProfileFrom(m_doc);
    m_saveTimer.start();
    emit profileChanged();
}

void Backend::set(const QString &path, const QVariant &value) {
    const QJsonValue json = QJsonValue::fromVariant(value);
    if (Store::get(m_profile, path) == json)
        return;
    const QJsonObject changed = Store::normalized(Store::set(m_profile, path, json), m_device->maxDpi(), m_device->ledCount());
    QJsonObject doc = m_doc;
    QJsonObject profiles = doc.value("profiles").toObject();
    profiles.insert(activeProfile(), changed);
    doc.insert("profiles", profiles);
    commit(doc, path);
}

void Backend::setLed(int index, const QString &color) {
    QJsonArray leds = m_profile.value("lighting").toObject().value("leds").toArray();
    if (index < 0 || index >= leds.size())
        return;
    leds[index] = color;
    set("lighting.leds", leds.toVariantList());
}

void Backend::selectStage(int stage) {
    set("dpi.active", stage);
}

void Backend::cycleStage(int step) {
    const QJsonObject dpi = m_profile.value("dpi").toObject();
    const int count = dpi.value("stages").toArray().size();
    if (count == 0)
        return;
    const int next = ((dpi.value("active").toInt(1) - 1 + step) % count + count) % count + 1;
    selectStage(next);
}

void Backend::setBinding(const QString &input, const QVariantMap &binding) {
    QJsonObject buttons = m_profile.value("buttons").toObject();
    const QJsonObject value = QJsonObject::fromVariantMap(binding);
    if (value.value("action").toString("default") == "default")
        buttons.remove(input);
    else
        buttons.insert(input, value);
    QJsonObject changed = m_profile;
    changed.insert("buttons", buttons);
    static const QStringList known{"BTN_LEFT", "BTN_RIGHT", "BTN_MIDDLE", "WHEEL_UP", "WHEEL_DOWN",
                                   "TILT_LEFT", "TILT_RIGHT", "BTN_SIDE", "BTN_EXTRA"};
    QJsonArray extra = changed.value("extraButtons").toArray();
    if (!known.contains(input) && !extra.contains(input))
        extra.append(input);
    changed.insert("extraButtons", extra);

    QJsonObject doc = m_doc;
    QJsonObject profiles = doc.value("profiles").toObject();
    profiles.insert(activeProfile(), changed);
    doc.insert("profiles", profiles);
    commit(doc);
}

void Backend::forgetButton(const QString &input) {
    QJsonObject changed = m_profile;
    QJsonObject buttons = changed.value("buttons").toObject();
    buttons.remove(input);
    changed.insert("buttons", buttons);
    QJsonArray extra;
    for (const auto &e : changed.value("extraButtons").toArray())
        if (e.toString() != input)
            extra.append(e);
    changed.insert("extraButtons", extra);
    QJsonObject doc = m_doc;
    QJsonObject profiles = doc.value("profiles").toObject();
    profiles.insert(activeProfile(), changed);
    doc.insert("profiles", profiles);
    commit(doc);
}

QVariantList Backend::buttons() const {
    struct Known { const char *id; const char *label; const char *where; };
    static const Known known[] = {
        {"BTN_LEFT", QT_TR_NOOP("Left button"), "top"},
        {"BTN_RIGHT", QT_TR_NOOP("Right button"), "top"},
        {"BTN_MIDDLE", QT_TR_NOOP("Wheel click"), "wheel"},
        {"WHEEL_UP", QT_TR_NOOP("Scroll up"), "wheel"},
        {"WHEEL_DOWN", QT_TR_NOOP("Scroll down"), "wheel"},
        {"TILT_LEFT", QT_TR_NOOP("Wheel tilt left"), "wheel"},
        {"TILT_RIGHT", QT_TR_NOOP("Wheel tilt right"), "wheel"},
        {"BTN_EXTRA", QT_TR_NOOP("Forward (front side button)"), "side"},
        {"BTN_SIDE", QT_TR_NOOP("Back (rear side button)"), "side"},
    };
    const QJsonObject bindings = m_profile.value("buttons").toObject();
    const QJsonArray macros = m_doc.value("macros").toArray();
    QVariantList list;
    auto add = [&](const QString &id, const QString &label, const QString &where, bool learned) {
        const QJsonObject binding = bindings.value(id).toObject();
        list << QVariantMap{
            {"id", id},
            {"label", label},
            {"where", where},
            {"learned", learned},
            {"fixed", id == "BTN_LEFT"},
            {"binding", binding.toVariantMap()},
            {"description", Macros::describe(binding, macros)},
            {"customized", !binding.isEmpty()},
        };
    };
    for (const auto &k : known)
        add(k.id, tr(k.label), k.where, false);
    for (const auto &e : m_profile.value("extraButtons").toArray())
        add(e.toString(), KeyCodes::label(e.toString()), "other", true);
    return list;
}

QString Backend::saveMacro(const QVariantMap &macro) {
    QJsonObject value = QJsonObject::fromVariantMap(macro);
    QString id = value.value("id").toString();
    if (id.isEmpty()) {
        id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
        value.insert("id", id);
    }
    if (value.value("name").toString().trimmed().isEmpty())
        value.insert("name", tr("Untitled macro"));
    QJsonArray macros = m_doc.value("macros").toArray();
    bool replaced = false;
    for (int i = 0; i < macros.size(); ++i)
        if (macros[i].toObject().value("id").toString() == id) {
            macros[i] = value;
            replaced = true;
        }
    if (!replaced)
        macros.append(value);
    QJsonObject doc = m_doc;
    doc.insert("macros", macros);
    commit(doc);
    return id;
}

void Backend::deleteMacro(const QString &id) {
    QJsonArray macros;
    for (const auto &m : m_doc.value("macros").toArray())
        if (m.toObject().value("id").toString() != id)
            macros.append(m);
    QJsonObject doc = m_doc;
    doc.insert("macros", macros);
    // A button that ran the macro goes back to doing what it did before.
    QJsonObject profiles = doc.value("profiles").toObject();
    for (const auto &name : profiles.keys()) {
        QJsonObject p = profiles.value(name).toObject();
        QJsonObject buttons = p.value("buttons").toObject();
        for (const auto &input : buttons.keys())
            if (buttons.value(input).toObject().value("macro").toString() == id)
                buttons.remove(input);
        p.insert("buttons", buttons);
        profiles.insert(name, p);
    }
    doc.insert("profiles", profiles);
    commit(doc);
}

bool Backend::switchProfile(const QString &name) {
    if (!m_doc.value("profiles").toObject().contains(name) || name == activeProfile())
        return false;
    QJsonObject doc = m_doc;
    doc.insert("activeProfile", name);
    commit(doc);
    return true;
}

bool Backend::newProfile(const QString &name, bool copyCurrent) {
    const QString clean = name.trimmed();
    QJsonObject profiles = m_doc.value("profiles").toObject();
    if (clean.isEmpty() || profiles.contains(clean))
        return false;
    profiles.insert(clean, copyCurrent ? m_profile : Store::defaultProfile());
    QJsonObject doc = m_doc;
    doc.insert("profiles", profiles);
    QJsonArray order = QJsonArray::fromStringList(this->profiles());
    order.append(clean);
    doc.insert("profileOrder", order);
    doc.insert("activeProfile", clean);
    commit(doc);
    return true;
}

bool Backend::renameProfile(const QString &from, const QString &to) {
    const QString clean = to.trimmed();
    QJsonObject profiles = m_doc.value("profiles").toObject();
    if (clean.isEmpty() || !profiles.contains(from) || profiles.contains(clean))
        return false;
    profiles.insert(clean, profiles.take(from));
    QStringList order = this->profiles();
    order.replace(order.indexOf(from), clean);
    QJsonObject doc = m_doc;
    doc.insert("profiles", profiles);
    doc.insert("profileOrder", QJsonArray::fromStringList(order));
    if (activeProfile() == from)
        doc.insert("activeProfile", clean);
    commit(doc);
    return true;
}

bool Backend::deleteProfile(const QString &name) {
    QJsonObject profiles = m_doc.value("profiles").toObject();
    if (!profiles.contains(name) || profiles.size() <= 1)
        return false;
    profiles.remove(name);
    QStringList order = this->profiles();
    order.removeAll(name);
    QJsonObject doc = m_doc;
    doc.insert("profiles", profiles);
    doc.insert("profileOrder", QJsonArray::fromStringList(order));
    if (activeProfile() == name)
        doc.insert("activeProfile", order.first());
    commit(doc);
    return true;
}

void Backend::startLearning() {
    m_remapper->pause();
    m_learnError = m_listener.start();
    if (!m_learnError.isEmpty())
        m_remapper->resume();
    emit learningChanged();
}

void Backend::stopLearning() {
    const bool was = m_listener.listening();
    m_listener.stop();
    if (was)
        m_remapper->resume();
    m_learnError.clear();
    emit learningChanged();
}

QString Backend::keyName(int nativeScanCode) const {
    // Wayland key events carry the XKB keycode, which is the evdev code + 8.
    return KeyCodes::name(nativeScanCode - 8);
}

QString Backend::keyLabel(const QString &name) const {
    return KeyCodes::label(name);
}

QString Backend::describeBinding(const QVariantMap &binding) const {
    return Macros::describe(QJsonObject::fromVariantMap(binding), m_doc.value("macros").toArray());
}

QString Backend::describeStep(const QVariantMap &step) const {
    const QString type = step.value("type").toString();
    const QString key = KeyCodes::label(step.value("key").toString());
    if (type == "tap") return tr("Press %1").arg(key);
    if (type == "down") return tr("Hold %1").arg(key);
    if (type == "up") return tr("Release %1").arg(key);
    if (type == "wait") return tr("Wait %1 ms").arg(step.value("ms").toInt());
    if (type == "text") return tr("Type “%1”").arg(step.value("text").toString());
    if (type == "wheel") {
        const QString d = step.value("direction").toString();
        const QString where = d == "up" ? tr("up") : d == "down" ? tr("down") : d == "left" ? tr("left") : tr("right");
        return tr("Scroll %1 × %2").arg(where).arg(qMax(1, step.value("amount").toInt()));
    }
    return type;
}

QStringList Backend::commonKeys() const {
    QStringList keys{"KEY_LEFTCTRL", "KEY_LEFTSHIFT", "KEY_LEFTALT", "KEY_LEFTMETA", "KEY_RIGHTALT"};
    for (char c = 'A'; c <= 'Z'; ++c)
        keys << QString("KEY_%1").arg(c);
    for (int i = 0; i <= 9; ++i)
        keys << QString("KEY_%1").arg(i);
    for (int i = 1; i <= 24; ++i)
        keys << QString("KEY_F%1").arg(i);
    keys << QStringList{"KEY_ESC", "KEY_TAB", "KEY_SPACE", "KEY_ENTER", "KEY_BACKSPACE", "KEY_DELETE",
                        "KEY_INSERT", "KEY_HOME", "KEY_END", "KEY_PAGEUP", "KEY_PAGEDOWN", "KEY_UP",
                        "KEY_DOWN", "KEY_LEFT", "KEY_RIGHT", "KEY_SYSRQ", "KEY_CAPSLOCK",
                        "KEY_MINUS", "KEY_EQUAL", "KEY_LEFTBRACE", "KEY_RIGHTBRACE", "KEY_SEMICOLON",
                        "KEY_APOSTROPHE", "KEY_GRAVE", "KEY_BACKSLASH", "KEY_COMMA", "KEY_DOT", "KEY_SLASH",
                        "KEY_PLAYPAUSE", "KEY_NEXTSONG", "KEY_PREVIOUSSONG", "KEY_STOPCD", "KEY_MUTE",
                        "KEY_VOLUMEUP", "KEY_VOLUMEDOWN", "KEY_MICMUTE", "KEY_BRIGHTNESSUP", "KEY_BRIGHTNESSDOWN",
                        "KEY_BACK", "KEY_FORWARD", "KEY_REFRESH", "KEY_COPY", "KEY_PASTE", "KEY_CUT", "KEY_UNDO",
                        "BTN_LEFT", "BTN_RIGHT", "BTN_MIDDLE", "BTN_SIDE", "BTN_EXTRA"};
    return keys;
}

QString Backend::themeHookPath() const {
    return QDir::homePath() + "/.config/omarchy/hooks/theme-set.d/omarazer";
}

bool Backend::themeHook() const {
    return QFile::exists(themeHookPath());
}

bool Backend::setThemeHook(bool enabled) {
    const QString path = themeHookPath();
    bool done = true;
    if (!enabled) {
        done = !QFile::exists(path) || QFile::remove(path);
    } else {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        done = file.open(QIODevice::WriteOnly)
            && file.write("#!/bin/sh\n"
                          "# Installed by OmaRazer (Lighting > Follow the theme while OmaRazer is closed).\n"
                          "# Recolors the mouse when the Omarchy theme changes and its lighting uses the accent.\n"
                          "command -v omarazer >/dev/null 2>&1 && exec omarazer theme-sync >/dev/null 2>&1\n") > 0;
        file.close();
        done = done && QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner
                                                       | QFile::ReadGroup | QFile::ExeGroup | QFile::ReadOther | QFile::ExeOther);
    }
    emit themeHookChanged();
    return done;
}
