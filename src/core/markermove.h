// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"

namespace Unbound {
// Follow a native drag even when Resolve replaces the graphics item. Match
// only the pressed marker and a single new position in the same scope.
class MarkerMove {
public:
    explicit MarkerMove(MarkerPaintStore &store):store(store) {}
    void begin(const MarkerPresentation &before,const MarkerProjection &marker,std::optional<int> x={}) {
        cancel();
        ++generation;
        source=marker;
        press=x;
        keys=before.markerKeys();
    }
    void pointer(int x) {if(press)offset=x-*press;}
    void cancel() {source.reset();keys.clear();released=false;press.reset();offset=0;}
    bool active() const {return source.has_value();}
    quint64 release() {released=true;return generation;}
    void expire(quint64 token) {if(released && token==generation)cancel();}
    void project(MarkerPresentation &next) {
        if(!source)return;
        MarkerProjection *destination=nullptr;
        for(auto &marker:next.markers) {
            if(marker.anchor.timeline!=source->anchor.timeline || marker.anchor.clip!=source->anchor.clip)continue;
            if(marker.anchor.key()==source->anchor.key()) {
                if(!released && offset && marker.duration==source->duration && marker.head==source->head)
                    dragPreview(marker,next.tracks);
                return;
            }
            if(keys.contains(marker.anchor.key()))continue;
            if(destination || (!source->native.isEmpty() && !marker.native.isEmpty() &&
                               marker.native!=source->native)) {
                cancel();
                return;
            }
            destination=&marker;
        }
        if(!destination || !store.find(source->anchor,source->native))return;
        if(!released) {
            destination->paintSource=source->anchor;
            return;
        }
        const bool saved=store.relocate(source->anchor,destination->anchor);
        logEvent("marker-color.move",{{"saved",saved},{"from",double(source->anchor.frame)},
                                     {"to",double(destination->anchor.frame)}});
        cancel();
    }
private:
    MarkerPaintStore &store;
    std::optional<MarkerProjection> source;
    QSet<QString> keys;
    std::optional<int> press;
    int offset=0;
    bool released=false;
    quint64 generation=0;
    // While Resolve draws a drag outline, the original item can still
    // report its old bounds. Move only the preview until the native edit lands.
    void dragPreview(MarkerProjection &marker,const QRect &tracks) const {
        if(marker.duration.isEmpty()) {
            marker.head.translate(offset,0);
            return;
        }
        const auto range=marker.duration;
        const auto edge=qMin(range.height(),range.width()/2);
        if(*press<=range.left()+edge) {
            marker.duration.setLeft(qMin(range.right()-1,range.left()+offset));
        } else if(*press>=range.right()-edge) {
            marker.duration.setRight(qMax(range.left()+1,range.right()+offset));
        } else marker.duration.translate(offset,0);
        marker.head.translate(marker.duration.left()-range.left(),0);
        marker.visibleDuration=marker.duration.intersected(QRectF(tracks.left(),range.top(),
                                                                    tracks.width(),range.height()));
    }
};
}
