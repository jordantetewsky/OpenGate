// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/clipcolorassignment.h"
#include "../../core/colorpresetpaint.h"
#include "nativefairlightclipidentity.h"
#include "nativefairlightpixmap.h"
#include <QPainterPath>
#include <QtMath>

namespace Unbound {
// Resolve a Fairlight clip fill to its portable document paint and keep the
// rasterized fill small enough to reuse during timeline redraws.
class MacNativeFairlightClipFill {
  public:
    using Rect = MacNativeFairlightPixmap::Rect;

    void invalidate() { clips.clear(); }

    const char *paint(void *renderer, const Rect &rect, int radius, const void *clip,
                     const std::function<bool()> &current) {
        if (!clip || !current()) return "draw-context";
        if (rect.right <= rect.left + 2 || rect.bottom <= rect.top + 2) return "small-rectangle";
        if (!clips.contains(clip)) {
            if (clips.size() >= 64) clips.clear();
            Cached next;
            MacNativeFairlightClipIdentity::withDocumentClip(clip,
                current, [&next](const MacClipColor::Target &target) {
                    MacClipColor::Record record(target);
                    next.failure = "document-record";
                    if (!record.open()) return false;
                    const auto value = record.get();
                    next.failure = "paint-metadata";
                    if (!value.valid || !value.present) return false;
                    auto assignment = ClipColorAssignment::decode(value.bytes);
                    next.failure = "paint-decode";
                    if (!assignment) return false;
                    next.failure = "native-fallback-mismatch";
                    if (!assignment->matchesNative(record.nativeColor())) return false;
                    next.assignment = std::move(assignment);
                    return true;
                });
            clips.insert(clip, std::move(next));
        }
        auto &cache = clips[clip];
        if (!cache.assignment) return cache.failure;
        const auto width = rect.right - rect.left;
        const auto height = rect.bottom - rect.top;
        if (width > 4096 || height > 1024) return "rectangle-dimensions";
        const QSize size(qCeil(width), qCeil(height));
        const auto api = MacNativeFairlightPixmap::api();
        if (!api.available()) return "graphics-api";
        if (cache.size != size || cache.radius != radius || !cache.pixmap.resource) {
            if (qint64(size.width()) * size.height() > 256 * 1024) return "texture-size";
            QImage image(size, QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) return "texture-allocation";
            image.fill(Qt::transparent);
            {
                QPainter painter(&image);
                const QRectF local(QPointF(0, 0), QSizeF(size));
                const auto interior = local.adjusted(1, 1, -1, -1);
                QPainterPath mask;
                mask.addRoundedRect(interior, qMax(0, radius - 1), qMax(0, radius - 1));
                painter.setRenderHint(QPainter::Antialiasing);
                painter.setClipPath(mask);
                raster.fill(painter, local, cache.assignment->paint, local);
            }
            cache.size = size;
            cache.radius = radius;
            cache.pixmap = api.create(image, 0);
        }
        if (!cache.pixmap.resource) return "texture-upload";
        const Rect source{0, 0, float(size.width()), float(size.height())};
        api.draw(renderer, rect, cache.pixmap, source, false);
        return nullptr;
    }

  private:
    struct Cached {
        std::optional<ClipColorAssignment> assignment;
        const char *failure = "document-identity";
        QSize size;
        int radius = 0;
        MacNativeFairlightPixmap::Pixmap pixmap;
    };
    QHash<const void *, Cached> clips;
    ColorPresetPaint raster;
};
} // namespace Unbound
