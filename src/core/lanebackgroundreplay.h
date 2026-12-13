// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolorpaint.h"
#include <QSet>

namespace Unbound {
// Insert paint after an explicitly identified native background fill. A page
// adapter must supply the exact primitive, color and lane bounds in scene
// coordinates. Geometry alone never enables drawing.
class LaneBackgroundReplay {
  public:
    struct Underlay {
        QRectF nativeBackground;
        QRectF laneBounds;
        QColor nativeColor;
        LaneColor lane;
    };
    using Underlays = QVector<Underlay>;

    void setUnderlays(Underlays next) { underlays = std::move(next); }
    bool isEmpty() const { return underlays.isEmpty(); }
    bool drewPaint() const { return !painted.isEmpty(); }
    QVector<QRectF> visibleBounds() const {
        QVector<QRectF> bounds;
        for (const auto &entry : underlays)
            if (entry.lane.opacity > 0)
                bounds.append(entry.nativeBackground.intersected(entry.laneBounds));
        return bounds;
    }
    void begin(const QTransform &sceneFromDevice) {
        inverse = sceneFromDevice;
        painted.clear();
    }
    void afterNativeRect(QPainter &target, const QRectF &rect, QColor color,
                         const QTransform &device) {
        if (target.compositionMode() != QPainter::CompositionMode_SourceOver ||
            target.opacity() != 1.0 || color.alpha() != 255)
            return;
        const auto sceneFromLocal = device * inverse;
        if (sceneFromLocal.type() > QTransform::TxScale) return;
        const auto bounds = sceneFromLocal.mapRect(rect);
        QVector<int> matches;
        for (int i = 0; i < underlays.size(); ++i) {
            const auto &entry = underlays.at(i);
            if (entry.nativeColor != color || entry.nativeBackground != bounds || painted.contains(i) ||
                entry.lane.opacity <= 0)
                continue;
            const auto strip = entry.laneBounds.intersected(bounds);
            if (strip.isEmpty()) continue;
            // Edit paints a section background once for several rows. Reject
            // overlapping assignments, since either could be the wrong row.
            for (const int previous : matches)
                if (underlays.at(previous).laneBounds.intersected(bounds).intersects(strip)) return;
            matches.append(i);
        }
        if (matches.isEmpty()) return;
        bool invertible = false;
        const auto localFromScene = sceneFromLocal.inverted(&invertible);
        if (!invertible) return;
        for (const int match : matches) {
            const auto &entry = underlays.at(match);
            painted.insert(match);
            paint.draw(target, localFromScene.mapRect(entry.laneBounds), rect, entry.lane);
        }
    }

  private:
    Underlays underlays;
    QTransform inverse;
    QSet<int> painted;
    LaneColorPaint paint;
};
} // namespace Unbound
