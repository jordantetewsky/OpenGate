// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolorpaint.h"
#include "fairlightgraphics.h"
#include <intrin.h>

namespace Unbound::WindowsFairlightGraphics {
// Fairlight imports a single color-fill routine for headers and Mixer strips.
// Keep one lease and let each surface filter the native callers it recognizes.
class PainterPass {
  public:
    using Fill = void (*)(void *, const QRectF &, const QColor &);
    using FloatFill = void (*)(void *, float, float, float, float, const QColor &);
    using Decorate = std::function<void(quintptr, void *, const QRectF &, const QColor &)>;
    Decorate header, mixer;
    std::function<void(quintptr, void *, const QRectF &)> marker;

    ~PainterPass() { if (owner == this) owner = nullptr; }
    bool attach(quintptr image) {
        if (owner == this) return true;
        if (owner || !image) return false;
        const auto lane = WindowsNativeImageIdentity::fairlight();
        if (!lane || image != lane.base) return false;
        const auto &profile = *lane.profile;
        const auto dll = verifiedImage();
        if (!dll) return false;
        api = Api::load();
        if (!api.painterDraw || !api.create || !api.destroy) return false;
        if (!fill)
            fill = reinterpret_cast<Fill>(GetProcAddress(dll, "?fillRect@UiGraphicsPainter@BmdDavUI@@QEAAXAEBVQRectF@@AEBVQColor@@@Z"));
        if (!floatFill)
            floatFill = reinterpret_cast<FloatFill>(GetProcAddress(dll, "?fillRect@UiGraphicsPainter@BmdDavUI@@QEAAXMMMMAEBVQColor@@@Z"));
        if (!pixmapStock) pixmapStock = api.painterDraw;
        if (!fillSlot.attach(image + profile.fillPainter, quintptr(fill), quintptr(draw))) return false;
        floatSlot.attach(image + profile.fillFloats, quintptr(floatFill), quintptr(drawFloats));
        pixmapSlot.attach(image + profile.pixmap, quintptr(pixmapStock), quintptr(drawPixmap));
        base = image;
        owner = this;
        return true;
    }

    std::shared_ptr<Pixmap> raster(QSize size, const LaneColor &tint) {
        QImage image(size, QImage::Format_ARGB32_Premultiplied);
        if (image.isNull()) return {};
        image.fill(Qt::transparent);
        QPainter painter(&image);
        const QRectF bounds(image.rect());
        material.draw(painter, bounds, bounds, tint);
        painter.end();
        return api.image(image);
    }

    void composite(void *painter, const QRectF &area, const Pixmap &contents, const QRectF &source) const {
        if (!area.isEmpty()) api.painterDraw(painter, area, contents.storage.data(), source, false);
    }

  private:
    static inline Fill fill = nullptr;
    static inline FloatFill floatFill = nullptr;
    static inline Api::PainterDraw pixmapStock = nullptr;
    static inline PainterPass *owner = nullptr;
    Slot fillSlot, floatSlot, pixmapSlot;
    Api api;
    LaneColorPaint material;
    quintptr base = 0;

    static bool gui() { return qApp && QThread::currentThread() == qApp->thread(); }

    static __declspec(noinline) void draw(void *painter, const QRectF &rect, const QColor &color) {
        const auto caller = quintptr(_ReturnAddress());
        fill(painter, rect, color);
        if (gui() && owner) {
            if (owner->header) owner->header(caller - owner->base, painter, rect, color);
            if (owner->mixer) owner->mixer(caller - owner->base, painter, rect, color);
        }
    }

    static __declspec(noinline) void drawFloats(void *painter, float x, float y, float w, float h,
                                               const QColor &color) {
        const auto caller = quintptr(_ReturnAddress());
        floatFill(painter, x, y, w, h, color);
        if (gui() && owner && owner->header)
            owner->header(caller - owner->base, painter, QRectF(x, y, w, h), color);
    }

    static __declspec(noinline) void drawPixmap(void *painter, const QRectF &rect, const void *pixmap,
                                                const QRectF &source, bool flag) {
        const auto caller = quintptr(_ReturnAddress());
        if (gui() && owner && owner->marker) owner->marker(caller - owner->base, painter, rect);
        pixmapStock(painter, rect, pixmap, source, flag);
    }
};
} // namespace Unbound::WindowsFairlightGraphics
