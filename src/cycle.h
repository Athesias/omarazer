#pragma once

#include <QColor>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>

// Spectrum and wave with the user's own colors and speed. The mouse's
// built-in spectrum and wave only run a fixed rainbow at a fixed speed (the
// driver hardcodes it), so these are drawn frame by frame instead: this is
// the math, shared by the background service that sends the frames and the
// tests. The window's drawing does the same in Colors.js.
//
// lighting.spectrum and lighting.wave are {"source": "mouse" | "custom",
// "colors": ["#rrggbb", ...], "seconds": one full cycle}.
namespace Cycle {
// True when the lighting needs OmaRazer to animate it.
bool animated(const QJsonObject &lighting);
// The default colors: a rainbow, as the mouse's own effects show it.
QJsonArray rainbow();
// The color at a position along the cycle of colors, wrapping around
// (0 and 1 are the first color).
QColor at(const QList<QColor> &stops, double position);
// The colors of every LED, in matrix order, `seconds` into the effect.
QList<QColor> frame(const QJsonObject &lighting, double seconds, int ledCount = 13);
}
