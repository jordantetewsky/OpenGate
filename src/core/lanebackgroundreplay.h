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
        int match = -1;
        for (int i = 0; i < underlays.size(); ++i) {
            const auto &entry = underlays.at(i);
            if (entry.nativeColor != color || entry.nativeBackground != bounds) continue;
            if (match >= 0) return;
            match = i;
        }
        if (match < 0 || painted.contains(match)) return;
        const auto &entry = underlays.at(match);
        bool invertible = false;
        const auto localFromScene = sceneFromLocal.inverted(&invertible);
        if (!invertible) return;
        painted.insert(match);
        paint.draw(target, localFromScene.mapRect(entry.laneBounds), rect, entry.lane);
    }

  private:
    Underlays underlays;
    QTransform inverse;
    QSet<int> painted;
    LaneColorPaint paint;
};
} // namespace Unbound
