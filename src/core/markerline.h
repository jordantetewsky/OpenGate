// SPDX-License-Identifier: MIT
#pragma once
#include <QJsonObject>
#include <optional>

namespace Unbound {
struct MarkerLine {
    enum Style { Solid, Dashed, Dotted };
    enum Layer { BehindClips, AboveClips, AbovePlayhead };
    enum Placement { Playhead, Cursor, Center };
    bool visible=false;
    int thickness=1;
    Style style=Solid;
    Layer layer=AboveClips;
    bool tint=false;
    int opacity=15;
    Placement placement=Playhead;
    bool notesFirst=false;
};

// An absent value inherits that one setting from Edit's display preferences.
struct MarkerLineOverrides {
    std::optional<bool> visible;
    std::optional<int> thickness;
    std::optional<MarkerLine::Style> style;
    std::optional<MarkerLine::Layer> layer{};
    std::optional<bool> tint{};
    std::optional<int> opacity{};
    MarkerLine resolve(MarkerLine base) const {
        base.visible=visible.value_or(base.visible);
        base.thickness=thickness.value_or(base.thickness);
        base.style=style.value_or(base.style);
        base.layer=layer.value_or(base.layer);
        base.tint=tint.value_or(base.tint);
        base.opacity=opacity.value_or(base.opacity);
        return base;
    }
    QJsonObject json() const {
        QJsonObject result;
        if(visible)result["visible"]=*visible;
        if(thickness)result["thickness"]=*thickness;
        if(style)result["style"]=int(*style);
        if(layer)result["layer"]=int(*layer);
        if(tint)result["tint"]=*tint;
        if(opacity)result["opacity"]=*opacity;
        return result;
    }
    static std::optional<MarkerLineOverrides> read(const QJsonObject &data) {
        MarkerLineOverrides result;
        if(data.contains("visible")) {
            if(!data["visible"].isBool())return {};
            result.visible=data["visible"].toBool();
        }
        if(data.contains("thickness")) {
            const auto width=data["thickness"].toInt(-1);
            if(width<1 || width>6)return {};
            result.thickness=width;
        }
        if(data.contains("style")) {
            const auto value=data["style"].toInt(-1);
            if(value<MarkerLine::Solid || value>MarkerLine::Dotted)return {};
            result.style=MarkerLine::Style(value);
        }
        if(data.contains("layer")) {
            const auto value=data["layer"].toInt(-1);
            if(value<MarkerLine::BehindClips || value>MarkerLine::AbovePlayhead)return {};
            result.layer=MarkerLine::Layer(value);
        }
        if(data.contains("tint")) {
            if(!data["tint"].isBool())return {};
            result.tint=data["tint"].toBool();
        }
        if(data.contains("opacity")) {
            const auto value=data["opacity"].toInt(-1);
            if(value<0 || value>100)return {};
            result.opacity=value;
        }
        return result;
    }
};
}
