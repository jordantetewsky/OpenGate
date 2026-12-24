// SPDX-License-Identifier: MIT
#pragma once
#include "nativeactivetimeline.h"
#include "nativedocumenttrackidentity.h"
#include "nativefairlightheadertint.h"
#include "nativefairlighttrackselection.h"
#include "../../core/lanecolormetadata.h"

namespace Unbound {
// Project verified native row geometry into the Fairlight viewport. Rasterize
// each material once for a given row size and crop, independent of scroll offset.
class MacNativeFairlightLaneTiles {
  public:
    struct Tile {
        QJsonObject appearance;
        bool textures;
        QRect bounds, visible;
        MacNativeFairlightPixmap::Pixmap pixmap;
    };

    void clear() {
        tiles.clear();
        headerRows.clear();
    }
    bool isEmpty() const { return tiles.isEmpty(); }
    const auto &current() const { return tiles; }
    const auto &headers() const { return headerRows; }

    std::optional<bool> sync(QWidget *canvas, QWidget *controls, const QPointer<QObject> &sequence,
                             const LaneColorMetadata::Assignments &assignments) {
        const auto rows = MacNativeFairlightTrackSelection::read(controls);
        const auto api = MacNativeFairlightPixmap::api();
        if (!rows || !api.available()) return {};
        const auto trackTop = canvas->mapFromGlobal(controls->mapToGlobal(QPoint())).y();
        const auto size = canvas->size();
        const auto laneArea = canvas->rect().intersected(QRect(0, trackTop, size.width(), size.height() - trackTop));
        QHash<QString, Tile> next;
        QVector<MacNativeFairlightHeaderTint::Row> nextHeaders;
        bool changed = false;
        const bool textures = ColorDisplaySettings::showTextures();
        for (const auto &row : *rows) {
            if (row.bounds.isEmpty() || (!row.busChannel && row.audioIndex < 0)) continue;
            const auto key = row.busChannel ? MacNativeFairlightBusIdentity::key(*row.busChannel) :
                MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(
                    MacNativeActiveTimeline::audioTrack(sequence, row.audioIndex).data())).key();
            const auto paint = assignments.constFind(key);
            if (paint == assignments.cend()) continue;
            nextHeaders.append({row.bounds, *paint, row.busChannel &&
                row.busChannel->first == MacNativeFairlightBusIdentity::flexBusKind});
            if (paint->opacity <= 0) continue;
            const QRect bounds(0, trackTop + row.bounds.y(), size.width(), row.bounds.height());
            const auto visible = bounds.intersected(laneArea);
            if (visible.isEmpty() || qint64(visible.width()) * visible.height() > 2 * 1024 * 1024) continue;
            const auto appearance = paint->json();
            const auto previous = tiles.constFind(key);
            if (previous != tiles.cend() && previous->appearance == appearance && previous->textures == textures &&
                previous->bounds.size() == bounds.size() && previous->visible.size() == visible.size() &&
                previous->visible.topLeft() - previous->bounds.topLeft() == visible.topLeft() - bounds.topLeft()) {
                changed |= previous->visible != visible;
                next.insert(key, {appearance, textures, bounds, visible, previous->pixmap});
                continue;
            }
            QImage image(visible.size(), QImage::Format_ARGB32_Premultiplied);
            if (image.isNull()) continue;
            image.fill(Qt::transparent);
            {
                QPainter painter(&image);
                painter.translate(-visible.topLeft());
                raster.draw(painter, bounds, visible, *paint);
            }
            auto pixmap = api.create(image, 0);
            if (pixmap.resource) {
                next.insert(key, {appearance, textures, bounds, visible, std::move(pixmap)});
                changed = true;
            }
        }
        changed |= next.size() != tiles.size();
        tiles = std::move(next);
        headerRows = std::move(nextHeaders);
        return changed;
    }

  private:
    QHash<QString, Tile> tiles;
    QVector<MacNativeFairlightHeaderTint::Row> headerRows;
    LaneColorPaint raster;
};
} // namespace Unbound
