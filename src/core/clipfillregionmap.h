// SPDX-License-Identifier: MIT
#pragma once
#include "colorpreset.h"
#include <QColor>
#include <QRectF>
#include <QSharedPointer>
#include <QVector>
namespace Unbound {
// Match solid body primitives to unambiguous clip bounds in viewport space.
struct ClipFillRegion {
    QRectF rect;
    QColor color;
    QRectF visible{};
    QSharedPointer<const ColorPreset> style{};
    QVector<QRectF> labels{};
    quintptr graphicsIdentity = 0; // Ephemeral QGraphicsObject address, never a project ID.
};
// A shared edge belongs to the clip on its right. Keep genuine overlaps
// ambiguous, including when a narrow native tile straddles that edge.
inline int clipPrimitiveOwner(const QVector<ClipFillRegion> &regions, const QRectF &tile,
                              bool styledOnly=false) {
    int owner=-1;
    const auto center=tile.center();
    for (int i=0;i<regions.size();++i) {
        const auto &r=regions[i];
        if (styledOnly && !r.style) continue;
        if (!r.rect.contains(center) || center.x()>=r.rect.right() || center.y()>=r.rect.bottom()) continue;
        if (!r.rect.adjusted(-3,-3,3,3).contains(tile)) continue;
        if (owner>=0) return -1;
        owner=i;
    }
    return owner;
}
// Resolve can switch to a flat, desaturated body at wide zooms. Allow
// the one-unit inset of the native border even on a very narrow clip.
inline bool clipBodyMatches(const ClipFillRegion &region, const QRectF &rect, QColor source) {
    if(rect.isEmpty() || region.rect.isEmpty() || !region.rect.adjusted(-1,-1,1,1).contains(rect))
        return false;
    const auto visible=region.visible.isEmpty()?region.rect:region.visible;
    const auto saturation=source.hsvSaturationF();
    if(saturation<=.1 || source.valueF()<=.2)return false;
    if(source.alpha()==255 && region.rect.contains(rect.center()) &&
       rect.adjusted(-1,-1,1,1).contains(visible))return true;
    // Retain the native batch rule for partial, saturated fills.
    if(saturation<=.25 || rect.width()*rect.height()<visible.width()*visible.height()*.35)
        return false;
    return !region.style || (rect.width()>=region.rect.width()*.9 &&
                             rect.height()>=region.rect.height()*.9);
}
inline QColor clipRegionReplacement(const QRectF &rect, QColor source,
                                    const QVector<ClipFillRegion> &regions) {
    if(rect.isEmpty() || !source.isValid() || source.alpha()==0 ||
       source.hsvSaturationF()<=.1 || source.valueF()<=.2)return {};
    QColor result;
    for (const auto &region : regions) {
        if (!clipBodyMatches(region, rect, source))
            continue;
        if (result.isValid() && result != region.color)
            return {}; // Ambiguous overlap stays native.
        result = region.color;
    }
    return result;
}
} // namespace Unbound
