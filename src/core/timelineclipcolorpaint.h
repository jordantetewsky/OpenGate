// SPDX-License-Identifier: MIT
#pragma once
#include "clipfillpaintdevice.h"
#include "clippainttrace.h"
#include "clipskinpaint.h"
#include "clipstylepaint.h"
#include "diagnostics.h"
#include "lanebackgroundreplay.h"
#include "timelineclipcolorbindings.h"
#include "timelineeditlanebackgroundprobe.h"
#include "timelinelanepresentation.h"
namespace Unbound {
// Scope one native capture's rectangular fills using the existing root bindings.
// The renderer retains pixels/damage; this adapter owns only report deduplication.
class TimelineClipColorPaint {
  public:
    bool renderProjected(QGraphicsView *view, QPainter *target,
                         const std::function<void(QPainter *)> &native,
                         LaneBackgroundReplay &lanes, TimelineLanePresentation *presentation,
                         const QRectF &area) {
        if (!presentation) return render(view, target, native, nullptr, area);
        const bool hasProjection = presentation->preparePaint();
        const auto initial = presentation->current();
        lanes.setUnderlays(initial);
        const auto before = presentation->revision();
        const bool painted = render(view, target, native, &lanes, area);
        if (!hasProjection) return painted;
        presentation->preparePaint();
        if (before == presentation->revision()) return painted;
        const auto updated = presentation->current();
        if (TimelineLanePresentation::samePaintIn(area, initial, updated)) return painted;

        // The first replay observed a native background in its new geometry.
        // Replace the capture before presenting it, including translucent pixels.
        target->save();
        target->setCompositionMode(QPainter::CompositionMode_Source);
        target->fillRect(area, Qt::transparent);
        target->restore();
        lanes.setUnderlays(updated);
        return render(view, target, native, &lanes, area);
    }

    bool render(QGraphicsView *view, QPainter *target,
                const std::function<void(QPainter *)> &native,
                LaneBackgroundReplay *lanes = nullptr, const QRectF &probeArea = {}) {
        auto bindings = TimelineClipColorBindings::find(view);
        const auto regions = bindings ? bindings->regions(probeArea) : QVector<ClipFillRegion>();
        bool invertible = false;
        const auto inverse = target->deviceTransform().inverted(&invertible);
        if (lanes && lanes->isEmpty()) lanes = nullptr;
        const bool inspectLanes = invertible && laneProbe.begin(view, probeArea, inverse);
        if ((!lanes && !inspectLanes && regions.isEmpty()) || !invertible) {
            native(target);
            return false;
        }
        trace.begin(regions, inverse, bindings ? bindings->revision() : 0);
        skins.begin(regions, trace.active() ? ClipSkinPaint::RejectedSkin(
                                                 [this](QRectF clip, QColor center, QSize size,
                                                        qint64 key) {
                                                     trace.rejectedSkin(clip, center, size, key);
                                                 })
                                           : ClipSkinPaint::RejectedSkin());
        const bool styled = std::any_of(regions.cbegin(), regions.cend(),
                                        [](const auto &r) { return bool(r.style); });
        ClipFillPaintDevice::PaintHooks hooks;
        if (lanes) lanes->begin(inverse);
        if (lanes || inspectLanes) {
            hooks.afterNativeRect = [this, lanes, inspectLanes](QPainter &p, const QRectF &rect, QColor color,
                                                               const QTransform &device) {
                if (inspectLanes) laneProbe.observe(p, rect, color, device);
                if (lanes) lanes->afterNativeRect(p, rect, color, device);
            };
        }
        ClipFillPaintDevice::RasterObserver raster;
        if (trace.active())
            raster = [this](const QRectF &r, const QTransform &device, const char *kind) {
                if (qstrcmp(kind, "pixmap") != 0)
                    trace.observe(kind, r, device, false);
            };
        if (styled) {
            styles.begin(regions, inverse, bindings->texturesEnabled());
            hooks.brush = [this](const QRectF &r, QColor c, const QTransform &device) {
                const auto result = styles.brush(r, c, device);
                trace.observe("solid-fill", r, device, result.style() != Qt::NoBrush, c);
                return result;
            };
            hooks.afterBody = [this](QPainter *p, const QRectF &r, const QTransform &device) {
                styles.afterBody(p, r, device);
            };
            hooks.pixmap = [this](QPainter *p, const QRectF &r, const QPixmap &image,
                                  const QRectF &s, const QTransform &device) {
                const bool mapped = styles.pixmap(p, r, image, s, device);
                trace.observe("pixmap", r, device, mapped, {}, image.size(), image.cacheKey(), s);
                return mapped;
            };
            hooks.text = [this](QPainter *p, const QPointF &position, const QTextItem &item,
                                const QTransform &device) {
                return styles.text(p, position, item, device);
            };
        }
        const auto result = ClipFillPaintDevice::mapRectangularFills(
            target,
            [this, regions, inverse, styled](const QRectF &r, QColor source,
                                             const QTransform &device) {
                const auto root = (device * inverse).mapRect(r);
                if (styled && styles.owns(root))
                    return QColor();
                const auto body = skins.mapBodyFill(root, source);
                return body.isValid() ? body : clipRegionReplacement(root, source, regions,&skins.lookup());
            },
            native, std::move(raster),
            [this, inverse, styled](const QRectF &r, const QPixmap &pixmap, const QRectF &source,
                                    const QTransform &device) {
                const auto root = (device * inverse).mapRect(r);
                return styled && styles.owns(root) ? QPixmap() : skins.map(root, pixmap, source);
            },
            std::move(hooks));
        if (inspectLanes) laneProbe.finish();
        if (skins.needsReplay()) {
            QPointer<QGraphicsView> alive = view;
            QTimer::singleShot(0, view, [alive] {
                if (alive) {
                    alive->scene()->invalidate();
                    alive->viewport()->update();
                }
            });
        }
        const bool replaced = result.changed > 0 || result.changedPixmaps > 0 || (lanes && lanes->drewPaint());
        if (!bindings || regions.isEmpty()) return replaced;
        const bool first = reported != bindings || revision != bindings->revision();
        if (first)
            reportedRaster = false;
        if (first || (!reportedRaster && result.changedPixmaps > 0)) {
            reported = bindings;
            revision = bindings->revision();
            reportedRaster = result.changedPixmaps > 0;
            logEvent("clip-color.viewport.paint", {{"changed_fill_commands", result.changed},
                                                   {"rectangles", result.trace.rects},
                                                   {"pixmaps", result.trace.pixmaps},
                                                   {"changed_skin_pixmaps", result.changedPixmaps},
                                                   {"regions", regions.size()},
                                                   {"project_writes", false}});
        }
        return replaced;
    }

  private:
    QPointer<TimelineClipColorBindings> reported;
    quint64 revision = 0;
    bool reportedRaster = false;
    ClipSkinPaint skins;
    ClipStylePaint styles{skins};
    ClipPaintTrace trace;
    TimelineEditLaneBackgroundProbe laneProbe;
};
} // namespace Unbound
