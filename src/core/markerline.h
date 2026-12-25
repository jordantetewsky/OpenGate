// SPDX-License-Identifier: MIT
#pragma once
#include <QJsonObject>
#include <optional>

namespace Unbound {
struct MarkerLine {
    enum Style { Solid, Dashed, Dotted };
    bool visible=false;
    int thickness=1;
    Style style=Solid;
};

// An absent value inherits that one setting from Edit's display preferences.
struct MarkerLineOverrides {
    std::optional<bool> visible;
    std::optional<int> thickness;
    std::optional<MarkerLine::Style> style;
    MarkerLine resolve(MarkerLine base) const {
        return {visible.value_or(base.visible),thickness.value_or(base.thickness),style.value_or(base.style)};
    }
    QJsonObject json() const {
        QJsonObject result;
        if(visible)result["visible"]=*visible;
        if(thickness)result["thickness"]=*thickness;
        if(style)result["style"]=int(*style);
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
        return result;
    }
};
}
