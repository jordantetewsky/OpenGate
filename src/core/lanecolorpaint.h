// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetpaint.h"
#include "lanecolor.h"
#include <QImage>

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
        const bool textured = style.texture != "flat" && style.strength > 0;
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
        QImage layer(pixels.size(), QImage::Format_ARGB32_Premultiplied);
        if (layer.isNull()) return;
        layer.setDevicePixelRatio(scale);
        layer.fill(Qt::transparent);
        const QPointF origin = QPointF(pixels.topLeft()) / scale;
        {
            QPainter painter(&layer);
            painter.translate(-origin);
            if (material == Material::Complete)
                preset.fill(painter, visible, style, laneBounds, false);
            preset.texture(painter, visible, style, laneBounds, {}, lane.textureScale / 100.0);
        }
        target.save();
        target.setClipRect(visible, Qt::IntersectClip);
        target.setOpacity(target.opacity() * lane.opacity / 100.0);
        target.drawImage(origin, layer);
        target.restore();
    }

  private:
    ColorPresetPaint preset;
};
} // namespace Unbound
