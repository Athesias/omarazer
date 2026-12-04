#pragma once

#include <QColor>
#include <QString>

// A temporary color that takes over the mouse's lighting until it's cleared,
// such as red while a coding agent waits for an answer (`omarazer alert`).
// It lives in a file under $XDG_RUNTIME_DIR, never in the profile, so it is
// gone after logout and every process that lights the mouse (the window, the
// command line, the lighting service) sees the same one.
namespace Alert {
// $XDG_RUNTIME_DIR/omarazer/alert, or a stand-in set for tests.
QString path();
void setPathForTesting(const QString &path);
// The alert's color, or an invalid color when there is no alert.
QColor color();
bool set(const QColor &color);
// True when there was an alert to clear.
bool clear();
}
