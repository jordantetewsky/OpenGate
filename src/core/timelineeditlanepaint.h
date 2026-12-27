// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolormetadata.h"
#include "timelinelanepresentation.h"
#include <QJsonArray>

namespace Unbound::TimelineEditLanePaint {

struct LaneBounds {
    QString key;
    QRectF background;
    QRectF bounds;
    QColor nativeColor;
    bool trackHeader = false;
};
using VisibleLanes = std::function<QVector<LaneBounds>()>;

// Translate effective track assignments into the observed Edit scene fills.
inline auto bind(QGraphicsView &root, VisibleLanes visibleLanes) {
    const QPointer<QGraphicsView> view = &root;
    const QPointer<QGraphicsScene> scene = root.scene();
    return [view, scene, visibleLanes = std::move(visibleLanes)](
               const LaneColorMetadata::Assignments &assignments) {
        if (!view || !scene || view->scene() != scene) return;
        const auto presentation = TimelineLanePresentation::ensure(view);
        if (assignments.isEmpty()) {
            presentation->setProjection(scene, {});
            presentation->publish(scene, {});
            return;
        }
        presentation->setProjection(scene, [view, scene, visibleLanes, assignments] {
            if (!view || !scene || view->scene() != scene) return;
            LaneBackgroundReplay::Underlays underlays;
            for (const auto &lane : visibleLanes()) {
                const auto paint = assignments.constFind(lane.key);
                if (paint != assignments.cend())
                    underlays.append({lane.background, lane.bounds, lane.nativeColor, lane.trackHeader
                        ? laneSurfaceTint(paint.value(), LaneTintSurface::TrackHeader) : paint.value()});
            }
            TimelineLanePresentation::ensure(view)->publish(scene, std::move(underlays));
        },true);
        presentation->refreshProjection();
    };
}

} // namespace Unbound::TimelineEditLanePaint
