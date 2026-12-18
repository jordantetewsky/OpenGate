// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/diagnostics.h"
#include "../../core/lanecolorpaint.h"
#include "nativefairlightcolorfill.h"
#include "nativefairlightheaderartwork.h"
#include "nativefairlightlanebinding.h"
#include "nativefairlightpixmap.h"
#include <QHash>
#include <QPointer>
#include <QWidget>

namespace Unbound {
// Tint Fairlight’s native track header backgrounds before the controls draw.
// Assignments are projected by the timeline.
class MacNativeFairlightHeaderTint {
  public:
    struct Row {
        QRect bounds;
        LaneColor paint;
        bool bus = false;
    };

    ~MacNativeFairlightHeaderTint() {
        if (owner == this) owner = nullptr;
        const bool markerReleased = markerLease.release().ok();
        if (!fill.detach() || !markerReleased) logEvent("lane-color.fairlight.header.release-failed");
    }

    void present(QWidget *controls, const QVector<Row> &rows) {
        if (!controls) {
            view.clear();
            tiles.clear();
            artwork.publish(nullptr, {});
            return;
        }
        QHash<int, Tile> next;
        bool changed = view != controls;
        const auto api = MacNativeFairlightPixmap::api();
        if (api.available()) {
            for (const auto &row : rows) {
                const auto swatch = laneSurfaceTint(row.paint, LaneTintSurface::TrackHeader);
                const auto appearance = swatch.json();
                const auto bounds = row.bounds;
                if (bounds.isEmpty() || qint64(bounds.width()) * bounds.height() > 1024 * 1024) continue;
                const auto cached = tiles.constFind(bounds.top());
                if (controls == view && cached != tiles.cend() && cached->bounds == bounds &&
                    cached->appearance == appearance && cached->bus == row.bus) {
                    next.insert(bounds.top(), *cached);
                    continue;
                }
                QImage image(bounds.size(), QImage::Format_ARGB32_Premultiplied);
                if (image.isNull()) continue;
                image.fill(Qt::transparent);
                {
                    QPainter painter(&image);
                    const QRectF local(image.rect());
                    raster.draw(painter, local, local, swatch);
                }
                auto pixmap = api.create(image, 0);
                if (pixmap.resource) {
                    next.insert(bounds.top(), {bounds, appearance, std::move(pixmap), row.bus});
                    changed = true;
                }
            }
        }
        changed |= next.size() != tiles.size();
        view = controls;
        tiles = std::move(next);
        changed |= !tiles.isEmpty() && owner != this;
        if ((!tiles.isEmpty() || artwork.available(view)) && !attach()) return;
        if (changed && view) {
            view->update();
            view->repaint();
        }
    }

    void presentControls(QWidget *controls, QVector<MacNativeFairlightHeaderArtwork::Row> rows) {
        const auto previous = view;
        if (controls && view != controls) {
            tiles.clear();
            view = controls;
        }
        const bool changed = artwork.publish(controls, std::move(rows));
        if (controls && artwork.available(controls) && !attach()) return;
        if (changed) {
            if (view && view->isVisible()) {
                view->update();
                view->repaint();
            }
            if (previous && previous != view && previous->isVisible()) previous->update();
        }
    }

  private:
    using Pixmap = MacNativeFairlightPixmap::Pixmap;
    using Draw = void (*)(void *, const QRectF &, const Pixmap &, const QRectF &, bool);
    struct Tile {
        QRect bounds;
        QJsonObject appearance;
        Pixmap pixmap;
        bool bus;
    };
    static inline MacNativeFairlightHeaderTint *owner = nullptr;
    QPointer<QWidget> view;
    QHash<int, Tile> tiles;
    MacNativeFairlightHeaderArtwork artwork;
    LaneColorPaint raster;
    MacNativeFairlightColorFill fill;
    NativePointerLease markerLease;
    static inline Draw drawPixmap = nullptr;
    std::optional<MacNativeFairlightLaneBinding::Header> binding;
    bool logged = false, loggedControls = false;

    void paintControls(void *painter, const MacNativeFairlightHeaderArtwork::Row &row,
                       const QRectF &damage) {
        if (!damage.intersects(row.controls)) return;
        MacNativeFairlightHeaderArtwork::paint(drawPixmap, painter, row, damage);
        if (!loggedControls) {
            loggedControls = true;
            logEvent("lane-color.fairlight.header.controls.native-draw");
        }
    }

    bool attach() {
        if (owner == this) return true;
        if (owner) return false;
        drawPixmap = reinterpret_cast<Draw>(dlsym(RTLD_DEFAULT,
            "_ZN8BmdDavUI17UiGraphicsPainter10drawPixmapERK6QRectFRKNS_8UiPixmapES3_b"));
        const auto native = MacNativeFairlightLaneBinding::resolveHeader();
        if (!drawPixmap || !native || !fill.attach(draw, native->slide))
            return false;
        binding = native;
        owner = this;
        const auto markerSlot = MacNativeFairlightColorImage::importSlot(std::uintptr_t(drawPixmap));
        if (!markerSlot || !markerLease.acquire(markerSlot, std::uintptr_t(drawPixmap),
                                 std::uintptr_t(drawBusMarker)).ok())
            logEvent("lane-color.fairlight.header.bus-marker-unavailable");
        return true;
    }

    static void drawBusMarker(void *painter, const QRectF &rect, const Pixmap &pixmap,
                              const QRectF &source, bool flag) {
        if (owner && owner->view && owner->view->isVisible() &&
            qApp && QThread::currentThread() == qApp->thread()) {
            const auto call = std::uintptr_t(__builtin_return_address(0)) - owner->binding->slide;
            // FlexBus draws its marker as a pixmap at the top of the row.
            const auto &markers = owner->binding->busMarkers;
            if (std::find(markers.begin(), markers.end(), call) != markers.end()) {
                const auto tile = owner->tiles.constFind(qRound(rect.top()));
                const auto controls = owner->artwork.at(qRound(rect.top()), owner->view);
                const bool tinted = tile != owner->tiles.cend() && tile->bus;
                const bool painted = controls && controls->bus;
                const QRect row = tinted ? tile->bounds : painted ? controls->bounds : QRect{};
                if (!row.isEmpty() && rect.width() > 0 && QRectF(row).contains(rect)) {
                    QRectF area(row);
                    area.setLeft(qMax(area.left(), rect.right()));
                    if (tinted && !area.isEmpty())
                        drawPixmap(painter, area, tile->pixmap, area.translated(-tile->bounds.topLeft()), false);
                    if (painted) owner->paintControls(painter, *controls, area);
                }
            }
        }
        drawPixmap(painter, rect, pixmap, source, flag);
    }

    static bool draw(MacNativeFairlightColorFill::Fill stock, std::uintptr_t call, void *painter,
                     const QRectF &rect, const QColor &background) {
        // Resolve paints the marker after the selection background. For
        // unselected rows it repaints the controls and, at compact heights,
        // the meter column before drawing their contents.
        constexpr int controlOffset = 27;
        if (!owner || !owner->view || !owner->view->isVisible() || rect.height() < 12) return false;
        const auto &native = *owner->binding;
        const bool marker = call == native.trackMarker && rect.width() == 4;
        const bool controls = std::find(native.controls.begin(), native.controls.end(), call) != native.controls.end();
        const bool meter = call == native.compactMeter && rect.width() == 36;
        if (!marker && !controls && !meter) return false;
        const int rowTop = qRound(rect.top()) - (controls ? controlOffset : 0);
        const auto tile = owner->tiles.constFind(rowTop);
        const auto art = owner->artwork.at(rowTop, owner->view);
        const bool tinted = tile != owner->tiles.cend();
        const QRect row = tinted ? tile->bounds : art ? art->bounds : QRect{};
        if (row.isEmpty() || qAbs(rect.bottom() - QRectF(row).bottom()) > 1)
            return false;
        QRectF area(row);
        if (marker)
            area.setLeft(qMax(area.left(), rect.right()));
        else
            area = area.intersected(rect);
        if (area.isEmpty()) return false;
        stock(painter, rect, background);
        if (tinted)
            owner->drawPixmap(painter, area, tile->pixmap, area.translated(-tile->bounds.topLeft()), false);
        if (art && art->bounds == row)
            owner->paintControls(painter, *art, area);
        if (!owner->logged) {
            owner->logged = true;
            logEvent("lane-color.fairlight.header.native-draw");
        }
        return true;
    }
};
} // namespace Unbound
