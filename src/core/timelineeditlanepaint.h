// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolormetadata.h"
#include "timelinelanepresentation.h"

namespace Unbound::TimelineEditLanePaint {

struct LaneBounds {
    QString key;
    QRectF background;
    QRectF bounds;
    QColor nativeColor;
};
using VisibleLanes = std::function<QVector<LaneBounds>()>;

// Translate effective track assignments into the observed Edit scene fills.
inline auto bind(QGraphicsView &root, VisibleLanes visibleLanes) {
    const QPointer<QGraphicsView> view = &root;
    const QPointer<QGraphicsScene> scene = root.scene();
    return [view, scene, visibleLanes = std::move(visibleLanes)](
               const LaneColorMetadata::Assignments &assignments) {
        if (!view || !scene || view->scene() != scene) return;
        LaneBackgroundReplay::Underlays underlays;
        if (!assignments.isEmpty()) {
            for (const auto &lane : visibleLanes()) {
                const auto paint = assignments.constFind(lane.key);
                if (paint != assignments.cend())
                    underlays.append({lane.background, lane.bounds, lane.nativeColor, paint.value()});
            }
        }
        if (view && scene && view->scene() == scene)
            TimelineLanePresentation::ensure(view)->publish(scene, std::move(underlays));
    };
}

} // namespace Unbound::TimelineEditLanePaint
