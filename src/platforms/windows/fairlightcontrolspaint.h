// SPDX-License-Identifier: MIT
#pragma once
#include "fairlightpainterpass.h"

namespace Unbound {
class WindowsFairlightControlsPaint {
  public:
    using PainterPass = WindowsFairlightGraphics::PainterPass;
    explicit WindowsFairlightControlsPaint(PainterPass &pass) : pass(pass) {
        pass.header = [this](auto caller, auto painter, const auto &rect, const auto &color) {
            if (!profile || !view || !view->isVisible() || color.alpha() != 255) return;
            if (caller == profile->headerStripe && rect.width() == 4)
                draw(painter, rect, true, false);
            else if (rect.width() > 12 && WindowsNativeFairlightProfile::includes(profile->headerBackgrounds, caller))
                draw(painter, rect, false, false);
        };
        pass.marker = [this](auto caller, auto painter, const auto &rect) {
            if (view && view->isVisible() && profile &&
                WindowsNativeFairlightProfile::includes(profile->headerMarkers, caller))
                draw(painter, rect, true, true);
        };
    }

    void present(QWidget *controls, quintptr image, const QHash<int, QPair<QRect, LaneColor>> &rows) {
        const auto lane = WindowsNativeImageIdentity::fairlight();
        profile = lane.base == image ? lane.profile : nullptr;
        bool changed = view != controls || tiles.size() != rows.size();
        QHash<int, Tile> next;
        if (profile && controls && !rows.isEmpty() && pass.attach(image)) {
            for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
                const auto &bounds = it->first;
                if (qint64(bounds.width()) * bounds.height() > 1024 * 1024) continue;
                const auto tint = laneSurfaceTint(it->second, LaneTintSurface::TrackHeader);
                const auto appearance = tint.json();
                const auto old = tiles.constFind(it.key());
                if (old != tiles.cend() && old->bounds == bounds && old->appearance == appearance) {
                    next.insert(it.key(), *old);
                    continue;
                }
                if (auto pixmap = pass.raster(bounds.size(), tint)) {
                    changed = true;
                    next.insert(it.key(), {bounds, appearance, std::move(pixmap)});
                }
            }
        }
        changed |= tiles.size() != next.size();
        view = controls;
        tiles = std::move(next);
        if (changed && view) view->update();
    }

  private:
    struct Tile {
        QRect bounds;
        QJsonObject appearance;
        std::shared_ptr<WindowsFairlightGraphics::Pixmap> pixmap;
    };
    PainterPass &pass;
    const WindowsNativeFairlightProfile::Profile *profile = nullptr;
    QPointer<QWidget> view;
    QHash<int, Tile> tiles;

    void draw(void *painter, const QRectF &rect, bool marker, bool shortMarker) const {
        if (rect.isEmpty()) return;
        auto row = tiles.constFind(qRound(rect.top()));
        if (row == tiles.cend() && !shortMarker) row = tiles.constFind(qRound(rect.top()) - 27);
        if (row == tiles.cend()) return;
        QRectF area(row->bounds);
        if (marker) {
            if (!area.contains(rect) || (!shortMarker && qAbs(rect.bottom() - area.bottom()) > 1)) return;
            area.setLeft(qMax(area.left(), rect.right()));
        } else {
            if (qAbs(rect.bottom() - area.bottom()) > 1) return;
            area = area.intersected(rect);
        }
        pass.composite(painter, area, *row->pixmap, area.translated(-row->bounds.topLeft()));
    }
};
} // namespace Unbound
