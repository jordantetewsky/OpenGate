// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativetimelineclippaint.h"
#include "../../core/timelineeditlanepaint.h"
#include "nativeedittrackidentity.h"

namespace Unbound {
// Supply the Windows Edit geometry and observed fill targets to the shared
// track painter. Only the native renderer's background rectangles are tinted.
class WindowsEditLanePaint final : public QObject {
  public:
    explicit WindowsEditLanePaint(QGraphicsView &view) : QObject(&view), view(&view) {
        setObjectName("openGateWindowsEditLanePaint");
    }

    void present(const LaneColorMetadata::Assignments &assignments) {
        if (!view || !view->scene() || !view->isVisible()) return;
        if (!assignments.isEmpty()) observeBackground();
        const QPointer<WindowsEditLanePaint> alive(this);
        auto bind = TimelineEditLanePaint::bind(*view, [alive] {
            return alive ? alive->visibleLanes() : QVector<TimelineEditLanePaint::LaneBounds>{};
        });
        bind(assignments);
    }

  private:
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> observedScene;

    void observeBackground() {
        const auto bounds = view->viewport()->size();
        if (bounds.isEmpty() || qint64(bounds.width()) * bounds.height() > 16LL * 1024 * 1024) return;
        if (!view->property("openGateLaneProbeEnabled").toBool())
            view->setProperty("openGateLaneProbeEnabled", true);
        if (observedScene != view->scene() || !view->property("openGateLaneBackgroundEvidence").isValid()) {
            bool invertible = false;
            const auto transform = view->viewportTransform();
            const auto area = transform.inverted(&invertible).mapRect(QRectF(QPointF{}, bounds));
            if (!invertible || area.isEmpty()) return;
            QImage image(bounds, QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) return;
            QPainter painter(&image);
            painter.setWorldTransform(transform);
            TimelineClipColorPaint capture;
            capture.render(view, &painter, [this, area](QPainter *target) {
                if (view && view->scene()) view->scene()->render(target, area, area, Qt::IgnoreAspectRatio);
            }, nullptr, area);
            if (view) observedScene = view->scene();
        }
        if (NativeTimelineClipPaint::usesOriginalViewport(view) &&
            !view->viewport()->findChild<QWidget *>("openGateNativeClipPaint", Qt::FindDirectChildrenOnly))
            new NativeTimelineClipPaint(view);
    }

    QVector<TimelineEditLanePaint::LaneBounds> visibleLanes() const {
        using namespace TimelineEditLanePaint;
        QVector<LaneBounds> result;
        const QColor bodyColor("#28282e"), headerColor("#212126");
        const auto layout = TimelineTrackHeaderLayout::discover(view);
        const auto append = [&](QGraphicsObject *header, const QRectF &bounds, QColor color, bool isHeader) {
            if (!header) return;
            const auto key = WindowsNativeEditTrackIdentity::inspect(header).key();
            if (key.isEmpty()) return;
            const auto candidates = TimelineEditLaneBackgroundProbe::evidence(*view, *header, isHeader)
                ["opaque_fill_candidates"].toArray();
            const auto fill = lastBackgroundFill(bounds, candidates, color);
            if (!fill.isEmpty()) result.append({key, fill, bounds, color, isHeader});
            if (isHeader) {
                const auto gutter = headerGutterFill(bounds, candidates, color);
                if (!gutter.isEmpty()) result.append({key, gutter, bounds, color, true});
            }
        };
        for (const auto &row : TimelineEditLaneRows::discover(*view, layout.nativeHeaderRows))
            append(row.header, row.sceneBounds, bodyColor, false);
        bool invertible = false;
        const auto sceneFromViewport = view->viewportTransform().inverted(&invertible);
        if (invertible)
            for (const auto &row : layout.nativeHeaderRows)
                append(row.header, sceneFromViewport.mapRect(row.viewportBounds), headerColor, true);
        return result;
    }
};
} // namespace Unbound
