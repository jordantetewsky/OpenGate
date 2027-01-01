// SPDX-License-Identifier: MIT
#pragma once
#include "colorpreset.h"
#include <QColor>
#include <QRectF>
#include <QSharedPointer>
#include <QVector>
#include <QHash>
#include <QtMath>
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
// A primitive can only belong to a clip near its center. Index the
// current capture once; even overlapping clips retain the same ownership
// checks. Small captures and unusually large bounds use the linear path.
class ClipRegionIndex {
public:
    static constexpr int minimumRegions=24;
    void reset(const QVector<ClipFillRegion> &regions) {
        cells.clear();
        if(regions.size()<minimumRegions)return;
        for(int i=0;i<regions.size();++i) {
            if(regions[i].rect.isEmpty())continue;
            // Flat fills can cross a one-pixel native border.
            const auto rect=regions[i].rect.adjusted(-1,-1,1,1);
            if(!qIsFinite(rect.left()) || !qIsFinite(rect.right()) ||
               !qIsFinite(rect.top()) || !qIsFinite(rect.bottom()) ||
               qAbs(rect.left())>INT_MAX || qAbs(rect.right())>INT_MAX ||
               qAbs(rect.top())>INT_MAX || qAbs(rect.bottom())>INT_MAX) {
                cells.clear();
                return;
            }
            const auto first=cell(rect.topLeft()),last=cell(rect.bottomRight());
            const auto columns=qint64(last.first)-first.first+1;
            const auto rows=qint64(last.second)-first.second+1;
            if(columns>256 || rows>256 || columns*rows>256) {
                cells.clear();
                return;
            }
            for(int x=first.first;x<=last.first;++x)
                for(int y=first.second;y<=last.second;++y)
                    cells[{x,y}].append(i);
        }
    }
    const QVector<int> *candidates(QPointF center) const {
        if(cells.isEmpty() || !qIsFinite(center.x()) || !qIsFinite(center.y()) ||
           qAbs(center.x())>INT_MAX || qAbs(center.y())>INT_MAX)return nullptr;
        const auto found=cells.constFind(cell(center));
        return found==cells.cend()?&empty:&found.value();
    }
private:
    static QPair<int,int> cell(QPointF p) {
        return {qFloor(p.x()/128.),qFloor(p.y()/64.)};
    }
    QHash<QPair<int,int>,QVector<int>> cells;
    QVector<int> empty;
};
// A shared edge belongs to the clip on its right. Keep genuine overlaps
// ambiguous, including when a narrow native tile straddles that edge.
inline int clipPrimitiveOwner(const QVector<ClipFillRegion> &regions, const QRectF &tile,
                              bool styledOnly=false,const ClipRegionIndex *index=nullptr) {
    int owner=-1;
    const auto center=tile.center();
    const auto candidates=index && regions.size()>=ClipRegionIndex::minimumRegions?index->candidates(center):nullptr;
    const int count=candidates?candidates->size():regions.size();
    for (int j=0;j<count;++j) {
        const int i=candidates?candidates->at(j):j;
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
                                    const QVector<ClipFillRegion> &regions,const ClipRegionIndex *index=nullptr) {
    if(rect.isEmpty() || !source.isValid() || source.alpha()==0 ||
       source.hsvSaturationF()<=.1 || source.valueF()<=.2)return {};
    QColor result;
    const auto candidates=index && regions.size()>=ClipRegionIndex::minimumRegions?index->candidates(rect.center()):nullptr;
    const int count=candidates?candidates->size():regions.size();
    for(int j=0;j<count;++j) {
        const auto &region=regions.at(candidates?candidates->at(j):j);
        if (!clipBodyMatches(region, rect, source))
            continue;
        if (result.isValid() && result != region.color)
            return {}; // Ambiguous overlap stays native.
        result = region.color;
    }
    return result;
}
} // namespace Unbound
