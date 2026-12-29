// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintlayer.h"

namespace Unbound {
// Follow a native drag even when Resolve replaces the graphics item. Match
// only the pressed marker and a single new position in the same scope.
class MarkerMove {
public:
    explicit MarkerMove(MarkerPaintStore &store):store(store) {}
    std::function<void(const MarkerAnchor &,const MarkerAnchor &)> relocated;
    void begin(const MarkerPresentation &before,const MarkerProjection &marker,std::optional<int> x={}) {
        cancel();
        ++generation;
        source=marker;
        press=x;
        keys=before.markerKeys();
    }
    void pointer(int x) {if(press)offset=x-*press;}
    void cancel() {source.reset();keys.clear();released=false;press.reset();offset=0;history.reset();}
    bool active() const {return source.has_value() || history.has_value();}
    // A native history command can also undo an unrelated edit. Wait for
    // the exact reverse transition before changing the persisted paint.
    quint64 followHistory(const MarkerPresentation &before,bool undo) {
        cancel();
        ++generation;
        for(auto it=moves.crbegin();it!=moves.crend();++it) {
            const auto &from=undo?it->to:it->from;
            const auto &to=undo?it->from:it->to;
            if(!contains(before,from) || contains(before,to))continue;
            history=Transition{from,to};
            released=true;
            break;
        }
        return generation;
    }
    quint64 release() {released=true;return generation;}
    void expire(quint64 token) {if(released && token==generation)cancel();}
    void project(MarkerPresentation &next,bool nativeRuler=false) {
        if(nativeRuler && ((source && source->anchor.clip.isEmpty() && released) ||
                          (history && history->from.clip.isEmpty()))) {
            cancel();
            return;
        }
        if(history) {
            const auto &from=history->from;
            const auto &to=history->to;
            if(contains(next,from) || !contains(next,to))return;
            for(const auto &marker:next.markers) {
                if(marker.anchor.timeline!=to.timeline || marker.anchor.key()!=to.key())continue;
                const bool saved=store.find(from,marker.native) && store.relocate(from,to);
                if(relocated && (saved || !store.find(from)))relocated(from,to);
                logEvent("marker-color.history",{{"saved",saved},{"from",double(from.frame)},{"to",double(to.frame)}});
                cancel();
                return;
            }
        }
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
        if(!destination)return;
        const bool hasPaint=store.find(source->anchor,source->native);
        if(!released) {
            if(hasPaint)destination->paintSource=source->anchor;
            return;
        }
        const bool saved=hasPaint && store.relocate(source->anchor,destination->anchor);
        const bool moved=saved || !store.find(source->anchor);
        if(relocated && moved)relocated(source->anchor,destination->anchor);
        if(moved && (saved || relocated)) {
            if(moves.size()>=128)moves.removeFirst();
            moves.append({source->anchor,destination->anchor});
        }
        logEvent("marker-color.move",{{"saved",saved},{"from",double(source->anchor.frame)},
                                     {"to",double(destination->anchor.frame)}});
        cancel();
    }
private:
    struct Transition {MarkerAnchor from,to;};
    QVector<Transition> moves;
    std::optional<Transition> history;
    static bool contains(const MarkerPresentation &frame,const MarkerAnchor &anchor) {
        for(const auto &marker:frame.markers)
            if(marker.anchor.timeline==anchor.timeline && marker.anchor.key()==anchor.key())return true;
        return false;
    }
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
