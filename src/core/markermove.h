// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"

namespace Unbound {
// Follow a native drag even when Resolve replaces the graphics item. Match
// only the pressed marker and a single new position in the same scope.
class MarkerMove {
public:
    explicit MarkerMove(MarkerPaintStore &store):store(store) {}
    void begin(const MarkerPresentation &before,const MarkerProjection &marker) {
        cancel();
        ++generation;
        if(!store.find(marker.anchor,marker.native))return;
        source=marker;
        keys=before.markerKeys();
    }
    void cancel() {source.reset();keys.clear();released=false;}
    bool active() const {return source.has_value();}
    quint64 release() {released=true;return generation;}
    void expire(quint64 token) {if(released && token==generation)cancel();}
    void project(MarkerPresentation &next) {
        if(!source)return;
        MarkerProjection *destination=nullptr;
        for(auto &marker:next.markers) {
            if(marker.anchor.timeline!=source->anchor.timeline || marker.anchor.clip!=source->anchor.clip)continue;
            if(marker.anchor.key()==source->anchor.key()) {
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
        if(!destination)return;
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
    bool released=false;
    quint64 generation=0;
};
}
