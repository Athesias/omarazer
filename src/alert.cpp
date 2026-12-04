#include "alert.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

static QString &testPath() {
    static QString path;
    return path;
}

namespace Alert {

QString path() {
    if (!testPath().isEmpty())
        return testPath();
    QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty())
        runtime = QDir::tempPath();
    return runtime + "/omarazer/alert";
}

void setPathForTesting(const QString &path) {
    testPath() = path;
}

QColor color() {
    QFile file(path());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    // A color name is all it holds; anything longer isn't ours.
    const QColor c(QString::fromUtf8(file.read(64)).trimmed());
    return c.isValid() ? c : QColor();
}

bool set(const QColor &color) {
    if (!color.isValid())
        return false;
    QDir().mkpath(QFileInfo(path()).absolutePath());
    QSaveFile file(path());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(color.name().toUtf8() + "\n");
    return file.commit();
}

bool clear() {
    return QFile::remove(path());
}

}
