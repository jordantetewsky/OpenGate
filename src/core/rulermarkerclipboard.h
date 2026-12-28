// SPDX-License-Identifier: MIT
#pragma once
#include "rulermarkerpersistence.h"

namespace Unbound {
// Clipboard contents are values, independent of the original timeline and
// of the native payload's lifetime. The first selected clip is the origin.
class RulerMarkerClipboard {
    using Snapshot=RulerMarkerChanges::Snapshot;
public:
    struct Paste {
        Snapshot markers;
        RulerMarkerPersistence::Removed decoration;
    };
    bool empty() const {return items.isEmpty();}
    void clear() {items.clear();}
    bool copy(const QString &timeline,qint64 origin,const QSet<qint64> &frames,const Snapshot &source,
              MarkerPaintStore &store,const MarkerBoxSession &boxes) {
        clear();
        if(frames.isEmpty() || boxes.timeline()!=timeline || origin<0 || origin>INT32_MAX)return false;
        QMap<qint64,Item> next;
        for(auto frame:frames) {
            if(!source.contains(frame) || frame<0 || frame>INT32_MAX)return false;
            const MarkerAnchor anchor{timeline,{},frame};
            if(store.suppressedRuler(anchor))return false;
            Item item{source[frame],{},boxes.layout(frame)};
            item.marker.token=0;
            item.marker.payloadKey.clear();
            if(const auto *record=store.find(anchor,item.marker.color))item.paint=*record;
            if(item.layout)item.layout->frame-=origin;
            next.insert(frame-origin,item);
        }
        items=std::move(next);
        return true;
    }
    std::optional<Paste> paste(qint64 origin,const Snapshot &existing) const {
        if(empty() || origin<0 || origin>INT32_MAX)return {};
        Paste result;
        for(auto it=items.cbegin();it!=items.cend();++it) {
            const auto frame=origin+it.key();
            if(frame<0 || frame>INT32_MAX || existing.contains(frame))return {};
            result.markers.insert(frame,it->marker);
            if(it->paint)result.decoration.paint.insert(frame,*it->paint);
            if(it->layout) {
                auto layout=*it->layout;
                layout.frame+=origin;
                if(layout.frame<0 || layout.frame>INT32_MAX)return {};
                result.decoration.layouts.insert(frame,layout);
            }
        }
        return result;
    }
private:
    struct Item {
        RulerMarkerChanges::Marker marker;
        MarkerPaintStore::Snapshot paint;
        std::optional<MarkerBoxLayoutStore::Layout> layout;
    };
    QMap<qint64,Item> items;
};
}
