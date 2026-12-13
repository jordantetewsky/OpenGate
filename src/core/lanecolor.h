// SPDX-License-Identifier: MIT
#pragma once
#include "colorpreset.h"
#include "clipcolorstock.h"
#include <optional>

namespace Unbound {
// Portable lane background, independent of Resolve's track and clip colors.
// Absence of an assignment represents the stock lane background.
struct LaneColor {
    static constexpr int defaultOpacity = 15;
    static constexpr int minimumTextureScale = 25;
    static constexpr int defaultTextureScale = 100;
    static constexpr int maximumTextureScale = 400;
    ColorPreset swatch;
    int opacity = defaultOpacity;
    QString textureOverride;
    int textureScale = defaultTextureScale;
    bool absoluteOpacity = false;

    static LaneColor fromSwatch(const ColorPreset &swatch) {
        const int opacity = swatch.category == resolveCategory ? defaultOpacity : qRound(swatch.opacity * 100);
        return {swatch, opacity, {}, defaultTextureScale, true};
    }

    static inline const QString resolveCategory = QStringLiteral("stock");

    static const QVector<ColorPreset> &resolveSwatches() {
        static const auto swatches = [] {
            QVector<ColorPreset> presets;
            for (const auto &entry : clipColorStockReferences()) {
                ColorPreset preset;
                preset.id = "resolve-stock-" + entry.first.toLower();
                preset.name = entry.first;
                preset.category = resolveCategory;
                preset.color = QColor(entry.second);
                presets.append(std::move(preset));
            }
            return presets;
        }();
        return swatches;
    }

    ColorPreset appearance() const {
        auto paint = swatch;
        if (absoluteOpacity)
            paint.opacity = 1;
        if (!textureOverride.isEmpty())
            paint.texture = textureOverride;
        return paint;
    }
    QJsonObject json() const {
        QJsonObject entry{{"schema", 1}, {"swatch", swatch.json()}, {"opacity", opacity},
                          {"textureOverride", textureOverride}, {"textureScale", textureScale}};
        if (absoluteOpacity)
            entry.insert("absoluteOpacity", true);
        return entry;
    }
    static std::optional<LaneColor> decode(const QJsonObject &json) {
        const auto opacity = json["opacity"].toDouble(-1);
        const auto scale = json.contains("textureScale") ?
            json["textureScale"].toDouble(-1) : defaultTextureScale;
        LaneColor lane;
        lane.absoluteOpacity = json["absoluteOpacity"].toBool();
        lane.textureOverride = json["textureOverride"].toString();
        QString error;
        if (json["schema"] != 1 || opacity < 0 || opacity > 100 || opacity != int(opacity) ||
            scale < minimumTextureScale || scale > maximumTextureScale || scale != int(scale) ||
            !json["textureOverride"].isString() ||
            (!lane.textureOverride.isEmpty() && !ColorPreset::textures().contains(lane.textureOverride)) ||
            !ColorPreset::parse(json["swatch"].toObject(), lane.swatch, error))
            return {};
        lane.opacity = int(opacity);
        lane.textureScale = int(scale);
        return lane;
    }
};
} // namespace Unbound
