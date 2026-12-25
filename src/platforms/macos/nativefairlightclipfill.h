// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/clipcolorassignment.h"
#include "../../core/colorpresetpaint.h"
#include "../../core/colordisplaysettings.h"
#include "nativefairlightclippreview.h"
#include "clipcolorassignmentbackend.h"
#include "nativefairlightpixmap.h"
#include <QPainterPath>

namespace Unbound {
// Resolve a Fairlight clip fill to its portable document paint and keep the
// rasterized fill small enough to reuse during timeline redraws.
class MacNativeFairlightClipFill {
  public:
    using Rect = MacNativeFairlightPixmap::Rect;

    void invalidate() { clips.clear(); }

    const char *paint(void *renderer, const Rect &rect, int radius, const void *clip,
                     QSize viewport, const std::function<bool()> &current) {
        if (!clip || !current()) return "draw-context";
        if (rect.right <= rect.left + 2 || rect.bottom <= rect.top + 2) return "small-rectangle";
        if (!clips.contains(clip)) {
            if (clips.size() >= 64) clips.clear();
            Cached next;
            const auto readPaint = [&next](const MacClipColor::Target &target) {
                next.assignment=MacNativeFairlightClipPreview::forClip(target);
                if (next.assignment) return true;
                const auto backend = document();
                if (!backend) {
                    next.failure = "document-backend";
                    return false;
                }
                const auto value = backend->readTarget(target);
                next.assignment = ClipColorAssignment::effective(value);
                next.failure = "paint-metadata";
                return next.assignment.has_value();
            };
            bool resolvedDocument = false;
            const auto read = [&](const auto &target) {
                resolvedDocument = true;
                return readPaint(target);
            };
            const auto readClip = [&](const void *renderClip) {
                const auto key = MacNativeFairlightClipIdentity::renderDocumentKey(renderClip);
                if (key)
                    MacNativeFairlightClipIdentity::withDocumentClip(key, current, read, &next.failure);
                if (!resolvedDocument && renderClip != key)
                    MacNativeFairlightClipIdentity::withDocumentClip(renderClip, current, read, &next.failure);
            };
            readClip(clip);
            if (!resolvedDocument) {
                if (const auto source = MacNativeFairlightClipIdentity::renderSourceClip(clip))
                    readClip(source);
                else
                    next.failure = "draw-clip-source-unresolved";
            }
            clips.insert(clip, std::move(next));
        }
        auto &cache = clips[clip];
        if (!cache.assignment) return cache.failure;
        const QRectF bounds(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
        const QRectF visible = bounds.intersected(QRectF(QPointF(), QSizeF(viewport)));
        if (visible.isEmpty()) return "outside-viewport";
        const auto pixels = visible.toAlignedRect();
        const auto size = pixels.size();
        const auto local = bounds.translated(-pixels.topLeft());
        const auto api = MacNativeFairlightPixmap::api();
        if (!api.available()) return "graphics-api";
        if (cache.size != size || cache.local != local || cache.radius != radius || !cache.pixmap.resource) {
            if (qint64(size.width()) * size.height() > 2 * 1024 * 1024) return "texture-size";
            QImage image(size, QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) return "texture-allocation";
            image.fill(Qt::transparent);
            {
                QPainter painter(&image);
                const auto interior = local.adjusted(1, 1, -1, -1);
                QPainterPath mask;
                mask.addRoundedRect(interior, qMax(0, radius - 1), qMax(0, radius - 1));
                painter.setRenderHint(QPainter::Antialiasing);
                painter.setClipPath(mask);
                raster.fill(painter, QRectF(QPointF(), QSizeF(size)), cache.assignment->paint, local,
                            ColorDisplaySettings::showTextures());
            }
            cache.size = size;
            cache.local = local;
            cache.radius = radius;
            cache.pixmap = api.create(image, 0);
        }
        if (!cache.pixmap.resource) return "texture-upload";
        const auto crop = visible.translated(-pixels.topLeft());
        const Rect source{float(crop.left()), float(crop.top()), float(crop.right()), float(crop.bottom())};
        const Rect destination{float(visible.left()), float(visible.top()),
                               float(visible.right()), float(visible.bottom())};
        api.draw(renderer, destination, cache.pixmap, source, false);
        return nullptr;
    }

  private:
    static MacClipColorAssignmentBackend *document() {
        static QPointer<MacClipColorAssignmentBackend> backend;
        if (!backend && qApp)
            for (auto child : qApp->children())
                if (auto candidate = dynamic_cast<MacClipColorAssignmentBackend *>(child)) {
                    backend = candidate;
                    break;
                }
        return backend;
    }
    struct Cached {
        std::optional<ClipColorAssignment> assignment;
        const char *failure = "document-identity";
        QSize size;
        QRectF local;
        int radius = 0;
        MacNativeFairlightPixmap::Pixmap pixmap;
    };
    QHash<const void *, Cached> clips;
    ColorPresetPaint raster;
};
} // namespace Unbound
