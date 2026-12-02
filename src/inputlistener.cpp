#include "inputlistener.h"

#include "keycodes.h"
#include "macros.h"

#include <QDir>
#include <QFile>

#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

InputListener::InputListener(const QString &sysInputDirectory, QObject *parent)
    : QObject(parent), m_sysInput(sysInputDirectory) {}

InputListener::~InputListener() { stop(); }

QString InputListener::start() {
    stop();
    const QDir dir(m_sysInput);
    QStringList denied;
    for (const auto &entry : dir.entryList({"event*"}, QDir::Dirs | QDir::System | QDir::NoDotAndDotDot)) {
        auto read = [](const QString &path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed().toLower() : QString();
        };
        const QString base = dir.filePath(entry) + "/device/id/";
        if (read(base + "vendor") != "1532" || !QStringList{"00cc", "00cd", "00d6", "00d7"}.contains(read(base + "product")))
            continue;
        const QByteArray node = ("/dev/input/" + entry).toLocal8Bit();
        const int fd = ::open(node.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            denied << QString::fromLocal8Bit(node);
            continue;
        }
        m_files << fd;
        auto *notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
        connect(notifier, &QSocketNotifier::activated, this, [this, fd] { readFrom(fd); });
        m_notifiers << notifier;
    }
    emit listeningChanged();
    if (!m_files.isEmpty())
        return {};
    if (!denied.isEmpty())
        return tr("Can't read the mouse's buttons (%1). Log out and back in so the openrazer group applies.")
            .arg(denied.join(", "));
    return tr("The mouse isn't connected.");
}

void InputListener::stop() {
    qDeleteAll(m_notifiers);
    m_notifiers.clear();
    for (int fd : m_files)
        ::close(fd);
    const bool was = !m_files.isEmpty();
    m_files.clear();
    if (was)
        emit listeningChanged();
}

void InputListener::readFrom(int fd) {
    input_event events[64];
    const ssize_t bytes = ::read(fd, events, sizeof events);
    if (bytes <= 0)
        return;
    for (size_t i = 0; i < size_t(bytes) / sizeof(input_event); ++i) {
        const input_event &e = events[i];
        if (e.type == EV_KEY && e.value == 1) {
            const QString name = Macros::inputFor(e.code);
            if (!name.isEmpty())
                emit pressed(name);
        } else if (e.type == EV_REL && e.code == REL_WHEEL && e.value != 0) {
            emit pressed(e.value > 0 ? "WHEEL_UP" : "WHEEL_DOWN");
        } else if (e.type == EV_REL && e.code == REL_HWHEEL && e.value != 0) {
            emit pressed(e.value > 0 ? "TILT_RIGHT" : "TILT_LEFT");
        }
    }
}
