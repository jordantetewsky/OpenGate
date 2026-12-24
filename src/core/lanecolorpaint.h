// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetpaint.h"
#include "colordisplaysettings.h"
#include "lanecolor.h"
#include <QImage>
#include <QCache>
#include <QDataStream>
#include <QJsonDocument>

namespace Unbound {
// Keep the saved gradient on controls at a fixed presentation strength.
enum class LaneTintSurface { TrackHeader, MixerStrip };

inline LaneColor laneSurfaceTint(const LaneColor &lane, LaneTintSurface surface) {
    auto swatch = lane.swatch;
    swatch.opacity = 1;
    swatch.texture = QStringLiteral("flat");
    swatch.strength = 0;
    if (surface == LaneTintSurface::MixerStrip) swatch.angle = 180;
    return {std::move(swatch), surface == LaneTintSurface::TrackHeader ? 8 : 20,
            {}, LaneColor::defaultTextureScale, true};
}

// Composite an OpenGate assignment during a surface's background paint pass.
// The caller supplies lane bounds in its native coordinates and paints the
// grid, clips and other foreground content afterward.
class LaneColorPaint {
  public:
    enum class Material { Complete, Color, Texture };

    void draw(QPainter &target, const QRectF &laneBounds, const QRectF &damage,
              const LaneColor &lane, Material material = Material::Complete) {
        if (lane.opacity <= 0 || !target.isActive()) return;
        const auto visible = laneBounds.intersected(damage);
        if (visible.isEmpty()) return;
        const auto style = lane.appearance();
        const bool textured = style.texture != "flat" && style.strength > 0 &&
                              ColorDisplaySettings::showTextures();
        if (material == Material::Texture && !textured) return;
        if (material == Material::Color || (material == Material::Complete && !textured)) {
            target.save();
            target.setOpacity(target.opacity() * lane.opacity / 100.0);
            preset.fill(target, visible, style, laneBounds, false);
            target.restore();
            return;
        }

        if (target.compositionMode() == QPainter::CompositionMode_SourceOver &&
            (material == Material::Texture || (lane.opacity == 100 && target.opacity() == 1.0))) {
            target.save();
            target.setOpacity(target.opacity() * lane.opacity / 100.0);
            if (material == Material::Complete)
                preset.fill(target, visible, style, laneBounds, false);
            preset.texture(target, visible, style, laneBounds, {}, lane.textureScale / 100.0);
            target.restore();
            return;
        }

        // Blend the finished texture and color once so the opacity slider
        // controls the whole background. Allocate only the damaged strip.
        const double scale = target.device()->devicePixelRatioF();
        const auto pixels = QRectF(visible.topLeft() * scale, visible.size() * scale).toAlignedRect();
        if (pixels.isEmpty() || qint64(pixels.width()) * pixels.height() > 8 * 1024 * 1024)
            return;
        const QPointF origin = QPointF(pixels.topLeft()) / scale;
        const auto localLane = laneBounds.translated(-origin);
        const auto localVisible = visible.translated(-origin);
        // The raster material is independent of opacity and absolute row
        // position. Preserve the exact fractional pixel phase in the key.
        QByteArray key;
        QDataStream stream(&key, QIODevice::WriteOnly);
        stream << QJsonDocument(style.json()).toJson(QJsonDocument::Compact)
               << pixels.size() << localLane << localVisible << scale
               << lane.textureScale << int(material);
        auto cached = materialCache.object(key);
        QImage layer;
        if (cached) {
            layer = *cached;
        } else {
            layer = QImage(pixels.size(), QImage::Format_ARGB32_Premultiplied);
            if (layer.isNull()) return;
            layer.setDevicePixelRatio(scale);
            layer.fill(Qt::transparent);
            {
                QPainter painter(&layer);
                if (material == Material::Complete)
                    preset.fill(painter, localVisible, style, localLane, false);
                preset.texture(painter, localVisible, style, localLane, {}, lane.textureScale / 100.0);
            }
            // QCache costs are KiB. Bound retained material across dense lanes
            // and changing track sizes to 32 MiB per painter.
            materialCache.insert(key, new QImage(layer), int((layer.sizeInBytes() + 1023) / 1024));
        }
        target.save();
        target.setClipRect(visible, Qt::IntersectClip);
        target.setOpacity(target.opacity() * lane.opacity / 100.0);
        target.drawImage(origin, layer);
        target.restore();
    }

  private:
    ColorPresetPaint preset;
    QCache<QByteArray, QImage> materialCache{32 * 1024};
};
} // namespace Unbound
