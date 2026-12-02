#include "cycle.h"

#include <cmath>

namespace Cycle {

bool animated(const QJsonObject &lighting) {
    const QString mode = lighting.value("mode").toString();
    return (mode == "spectrum" || mode == "wave")
        && lighting.value(mode).toObject().value("source").toString() == "custom";
}

QJsonArray rainbow() {
    return {"#ff0000", "#ffff00", "#00ff00", "#00ffff", "#0000ff", "#ff00ff"};
}

QColor at(const QList<QColor> &stops, double position) {
    if (stops.isEmpty())
        return Qt::black;
    const int n = stops.size();
    const double f = (position - std::floor(position)) * n;
    const int k = int(f) % n;
    const double t = f - std::floor(f);
    const QColor &a = stops[k], &b = stops[(k + 1) % n];
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

QList<QColor> frame(const QJsonObject &lighting, double seconds, int ledCount) {
    const QString mode = lighting.value("mode").toString();
    const QJsonObject cycle = lighting.value(mode).toObject();
    QList<QColor> stops;
    for (const auto &c : cycle.value("colors").toArray())
        stops << QColor(c.toString());
    if (stops.isEmpty())
        for (const auto &c : rainbow())
            stops << QColor(c.toString());
    const double phase = seconds / qMax(0.2, cycle.value("seconds").toDouble(4));

    QList<QColor> colors;
    for (int i = 0; i < ledCount; ++i) {
        if (mode != "wave") {
            colors << at(stops, phase);
            continue;
        }
        // Across the mouse: the underglow from the thumb side around to the
        // right side, with the logo and the wheel in the middle. One whole
        // cycle of colors spans the mouse, and it moves the chosen way.
        const int strip = ledCount - 2;
        const double x = i < 2 || strip < 2 ? 0.5 : double(i - 2) / (strip - 1);
        const bool leftToRight = lighting.value("waveDirection").toInt(1) != 2;
        colors << at(stops, leftToRight ? phase - x : phase + x);
    }
    return colors;
}

}
