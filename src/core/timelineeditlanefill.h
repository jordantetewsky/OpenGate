// SPDX-License-Identifier: MIT
#pragma once
#include <QColor>
#include <QJsonArray>
#include <QJsonObject>
#include <QRectF>

namespace Unbound::TimelineEditLaneFill {

enum class Surface { Body, Header };
struct Fill {
    QRectF rect;
    QColor color;
};

inline bool matches(QColor color, Surface surface) {
    if (surface == Surface::Header) return color == QColor(33, 33, 38) || color == QColor(33, 33, 33);
    return color == QColor(40, 40, 46) || color == QColor(40, 40, 40);
}

// Use the last complete fill after the divider. A header gutter has a
// separate narrow fill that Resolve can draw over the header background.
inline Fill last(const QRectF &lane, const QJsonArray &candidates, Surface surface, bool gutter = false) {
    const auto interior = lane.adjusted(.5, .5, -.5, -.5);
    Fill result;
    if (interior.isEmpty()) return result;
    for (const auto &candidate : candidates) {
        const auto command = candidate.toObject();
        const QColor color(command["color"].toString());
        const auto coordinates = command["rect"].toArray();
        if (!matches(color, surface) || coordinates.size() != 4) continue;
        const QRectF rect(coordinates[0].toDouble(), coordinates[1].toDouble(),
                          coordinates[2].toDouble(), coordinates[3].toDouble());
        if (gutter) {
            const auto side = rect.intersected(lane);
            if (side.width() >= 2 && side.width() <= 16 && side.left() - lane.left() <= 8 &&
                side.height() >= lane.height() - 1) result = {rect, color};
        } else if (qAbs(rect.left() - lane.left()) <= .5 && rect.contains(interior)) {
            result = {rect, color};
        }
    }
    return result;
}

} // namespace Unbound::TimelineEditLaneFill
