// SPDX-License-Identifier: MIT
#pragma once
#include <QJsonArray>
#include "nativearrangementplan.h"

namespace Unbound {
// The existing arrangement format remains the entry for each native region.
struct NativeWorkspaceLayoutPlan {
    static QList<QJsonObject> layouts(const QJsonObject &value) {
        QList<QJsonObject> result;
        if (value["version"]==2) {
            for (const auto &item:value["layouts"].toArray()) result.append(item.toObject());
        } else if (!value.isEmpty()) result.append(value);
        return result;
    }
    static QJsonObject encode(const QList<QJsonObject> &regions) {
        if (regions.size()<2) return regions.value(0);
        QJsonArray values;
        for (const auto &region:regions) values.append(region);
        return {{"version",2},{"page","edit"},{"layouts",values}};
    }
    static QSet<QString> members(const QJsonObject &region) {
        const auto keys=region["panels"].toObject().keys();
        QSet<QString> result(keys.begin(),keys.end());
        const auto anchor=region["anchor"].toString();
        if (!anchor.isEmpty()) result.insert(anchor);
        return result;
    }
    static QString validate(const QJsonObject &value,const QSet<QString> &available) {
        if (value.isEmpty()) return {};
        const auto regions=layouts(value);
        if (value["version"]==2 && (value["page"]!="edit" || regions.size()<2 ||
                                    regions.size()>available.size()))
            return QStringLiteral("The saved native workspace has invalid regions.");
        QSet<QString> claimed;
        bool pageRoot=false;
        for (const auto &region:regions) {
            NativeArrangementPlan plan;
            const auto error=NativeArrangementPlan::parse(region,"edit",available,plan);
            if (!error.isEmpty()) return error;
            if (plan.anchor.isEmpty()) {
                if (pageRoot || (plan.managed && regions.size()>1))
                    return QStringLiteral("The saved regions cannot share this page layout.");
                pageRoot=true;
            }
            const auto panels=members(region);
            if (claimed.intersects(panels))
                return QStringLiteral("A panel belongs to more than one native region.");
            claimed.unite(panels);
        }
        return {};
    }
};
}
