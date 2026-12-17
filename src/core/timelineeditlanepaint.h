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

// A short first audio row can be wholly covered by the divider fill and
// then by the actual section background. The last complete fill wins.
inline QRectF lastBackgroundFill(const QRectF &lane, const QJsonArray &candidates, QColor color) {
    const auto interior = lane.adjusted(.5, .5, -.5, -.5);
    if (interior.isEmpty()) return {};
    QRectF background;
    const auto name = color.name();
    for (const auto &candidate : candidates) {
        const auto command = candidate.toObject();
        const auto coordinates = command["rect"].toArray();
        if (command["color"] != name || coordinates.size() != 4) continue;
        const QRectF rect(coordinates[0].toDouble(), coordinates[1].toDouble(),
                          coordinates[2].toDouble(), coordinates[3].toDouble());
        if (qAbs(rect.left() - lane.left()) <= .5 && rect.contains(interior))
            background = rect;
    }
    return background;
}

// Resolve can replay a separate gray gutter over the full header background.
inline QRectF headerGutterFill(const QRectF &lane, const QJsonArray &candidates, QColor color) {
    QRectF gutter;
    for (const auto &candidate : candidates) {
        const auto command = candidate.toObject();
        const auto coordinates = command["rect"].toArray();
        if (command["color"] != color.name() || coordinates.size() != 4) continue;
        const QRectF rect(coordinates[0].toDouble(), coordinates[1].toDouble(),
                          coordinates[2].toDouble(), coordinates[3].toDouble());
        const auto side = rect.intersected(lane);
        if (side.width() >= 2 && side.width() <= 16 && side.left() - lane.left() <= 8 &&
            side.height() >= lane.height() - 1) gutter = rect;
    }
    return gutter;
}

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
        });
        presentation->refreshProjection();
    };
}

} // namespace Unbound::TimelineEditLanePaint
