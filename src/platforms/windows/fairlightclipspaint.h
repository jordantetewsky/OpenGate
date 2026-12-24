// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/clipcolorassignment.h"
#include "../../core/colorpresetpaint.h"
#include "../../core/colordisplaysettings.h"
#include "fairlightgraphics.h"
#include "nativefairlightclipidentity.h"
#include <QPainterPath>

namespace Unbound {
// Scope custom paint to the native clip body so the stock waveform and labels
// continue to draw above it. Cache the document read and clipped raster.
class WindowsFairlightClipsPaint {
  public:
    ~WindowsFairlightClipsPaint() {
        if (binding().owner == this) binding().owner = nullptr;
    }

    void present(QWidget *widget, quintptr image, bool changed) {
        if (canvas != widget || changed) clips.clear();
        canvas = widget;
        if (!canvas || !attach(image)) return;
        if (changed) invalidate();
    }

    void historyChanged() {
        clips.clear();
        invalidate();
    }

  private:
    using Rect = WindowsFairlightGraphics::Rect;
    using Color = WindowsFairlightGraphics::Color;
    using Entry = bool (*)(void *, const void *, const void *, const void *, const void *, const void *const *,
                           const void *, const void *, unsigned, const void *, unsigned, const void *,
                           const void *, const void *, bool, bool);
    using Rounded = void (*)(void *, const Rect *, int, const void *, const Color &, int, int);
    struct Binding {
        WindowsFairlightGraphics::Api api;
        WindowsFairlightClipsPaint *owner = nullptr;
        Entry entry = nullptr;
        Rounded rounded = nullptr;
        quintptr image = 0;
    };
    struct Clip {
        std::optional<ClipColorAssignment> assignment;
        QSize size;
        QRectF local;
        int radius = 0;
        std::shared_ptr<WindowsFairlightGraphics::Pixmap> pixmap;
    };

    static Binding &binding() {
        static auto *value = new Binding;
        return *value;
    }

    static inline thread_local const void *renderClip = nullptr;
    WindowsFairlightGraphics::Slot entrySlot, roundedSlot;
    QPointer<QWidget> canvas;
    QHash<const void *, Clip> clips;
    ColorPresetPaint raster;

    bool attach(quintptr image) {
        auto &state = binding();
        if (!image || (state.owner && state.owner != this)) return false;
        if (!state.rounded) {
            const auto library = WindowsFairlightGraphics::verifiedImage();
            if (!library) return false;
            state.api = WindowsFairlightGraphics::Api::load();
            state.rounded = reinterpret_cast<Rounded>(GetProcAddress(library,
                "?DrawRoundedRectsImp@GraphicsRenderer@BmdDavUI@@IEAAXPEBUUiGraphicsRectf@2@HAEBUUiGraphicsPen@2@AEBUUiGraphicsColorf@2@HW4CornerStyle@12@@Z"));
            state.entry = reinterpret_cast<Entry>(image + 0xa01060);
        }
        if (!state.api.draw || !state.api.create || !state.api.destroy || !state.rounded ||
            !roundedSlot.attach(image + 0x1272e38, quintptr(state.rounded), quintptr(rounded)) ||
            !entrySlot.attach(image + 0x1874f40, quintptr(state.entry), quintptr(drawEntry))) return false;
        state.image = image;
        state.owner = this;
        return true;
    }

    void invalidate() {
        quint8 dirty = 0;
        if (!canvas || !canvas->isVisible() || binding().owner != this ||
            !WindowsNativeEditTrackIdentity::read(quintptr(canvas.data()), 0x180c50, dirty) || dirty > 1) return;
        _InterlockedExchange8(reinterpret_cast<volatile CHAR *>(quintptr(canvas.data()) + 0x180c50), 1);
        canvas->update();
    }

    static bool drawEntry(void *list, const void *a, const void *b, const void *c, const void *d,
                          const void *const *entry, const void *e, const void *f, unsigned g, const void *h,
                          unsigned i, const void *j, const void *k, const void *l, bool m, bool n) {
        const auto previous = renderClip;
        renderClip = nullptr;
        const auto reset = qScopeGuard([previous] { renderClip = previous; });
        auto &state = binding();
        if (state.owner && qApp && QThread::currentThread() == qApp->thread()) {
            quintptr element = 0, clip = 0;
            using WindowsNativeEditTrackIdentity::read;
            if (read(quintptr(entry), 0, element) && read(element, 0x18, clip))
                renderClip = reinterpret_cast<const void *>(clip);
        }
        return state.entry(list, a, b, c, d, entry, e, f, g, h, i, j, k, l, m, n);
    }

    static __declspec(noinline) void rounded(void *renderer, const Rect *rect, int count,
                                             const void *pen, const Color &fill, int radius, int corners) {
        const auto caller = quintptr(_ReturnAddress());
        auto &state = binding();
        state.rounded(renderer, rect, count, pen, fill, radius, corners);
        if (state.owner && caller == state.image + 0xb44e80 && renderClip && rect && count == 1)
            state.owner->composite(renderer, *rect, radius);
    }

    void composite(void *renderer, const Rect &rect, int radius) {
        if (!canvas || !canvas->isVisible() || rect.right <= rect.left + 2 || rect.bottom <= rect.top + 2) return;
        const auto bounds = rect.qt();
        const auto visible = bounds.intersected(QRectF(canvas->rect()));
        if (visible.isEmpty()) return;
        auto cache = clips.find(renderClip);
        if (cache == clips.end()) {
            if (clips.size() >= 64) clips.clear();
            Clip next;
            if (const auto target = WindowsNativeFairlightClipIdentity::renderedClip(binding().image, renderClip))
                if (const auto record = WindowsNativeClipColorRecord::read(*target))
                    if (auto paint = ClipColorAssignment::decode(record->bytes);
                        paint && paint->matchesNative(record->nativeColor)) next.assignment = std::move(paint);
            cache = clips.insert(renderClip, std::move(next));
        }
        if (!cache->assignment) return;
        const auto pixels = visible.toAlignedRect();
        const auto size = pixels.size();
        const auto local = bounds.translated(-pixels.topLeft());
        const auto &api = binding().api;
        if (cache->size != size || cache->local != local || cache->radius != radius || !cache->pixmap) {
            if (qint64(size.width()) * size.height() > 2 * 1024 * 1024) return;
            QImage image(size, QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) return;
            image.fill(Qt::transparent);
            {
                QPainter painter(&image);
                QPainterPath mask;
                mask.addRoundedRect(local.adjusted(1, 1, -1, -1), qMax(0, radius - 1), qMax(0, radius - 1));
                painter.setRenderHint(QPainter::Antialiasing);
                painter.setClipPath(mask);
                raster.fill(painter, QRectF(QPointF(), QSizeF(size)), cache->assignment->paint, local,
                            ColorDisplaySettings::showTextures());
            }
            cache->size = size;
            cache->local = local;
            cache->radius = radius;
            cache->pixmap = api.image(image);
        }
        if (cache->pixmap)
            api.draw(renderer, Rect::from(visible), cache->pixmap->storage.data(),
                     Rect::from(visible.translated(-pixels.topLeft())), false);
    }
};
} // namespace Unbound
