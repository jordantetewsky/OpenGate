// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxsession.h"

namespace Unbound {
// Native history owns the edit. Observe its completed result once, including
// Undo and Redo. Only deleted metadata needs a temporary inverse record.
class RulerMarkerPersistence {
public:
    using Snapshot=RulerMarkerChanges::Snapshot;
    enum class Action {Edit,Undo,Redo};
    explicit RulerMarkerPersistence(MarkerPaintStore &store,MarkerBoxSession &boxes)
        :store(store),boxes(boxes) {}
    std::function<void(const QString &,const RulerMarkerChanges &,const MarkerBoxLayoutStore::Layouts &)> apply;
    bool tracking(const QString &timeline) const {return snapshots.contains(timeline);}
    void acknowledge(const QString &timeline,const Snapshot &snapshot) {
        if(!snapshots.contains(timeline) && snapshots.size()>=16)snapshots.erase(snapshots.begin());
        snapshots[timeline]=snapshot;
    }
    // The grouped drag already owns a native history callback. Advance its
    // baseline by the exact displacement even when Undo runs metadata first.
    void acknowledgeMove(const QString &timeline,const RulerMarkerChanges &change) {
        if(!tracking(timeline))return;
        auto &snapshot=snapshots[timeline];
        Snapshot moved;
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it)
            if(snapshot.contains(it.key()))moved.insert(it.value(),snapshot.take(it.key()));
        for(auto it=moved.cbegin();it!=moved.cend();++it)snapshot.insert(it.key(),it.value());
    }
    bool reconcile(const QString &timeline,const std::optional<Snapshot> &current,Action action=Action::Edit) {
        if(timeline.isEmpty() || !current || boxes.timeline()!=timeline)return false;
        if(!tracking(timeline)) {
            acknowledge(timeline,*current);
            return true;
        }
        const auto &before=snapshots[timeline];
        const auto change=RulerMarkerChanges::compare(before,*current);
        if(!change.empty()) {
            Removed removed{timeline,before,*current,{},{}};
            for(auto frame:change.removed) {
                if(auto paint=store.find({timeline,{},frame}))removed.paint.insert(frame,*paint);
                if(auto layout=boxes.layout(frame))removed.layouts.insert(frame,*layout);
            }
            const auto restore=action==Action::Edit?Removed{}:inverse(timeline,before,*current);
            if(!store.rebindRuler(timeline,change,restore.paint))return false;
            if(apply)apply(timeline,change,restore.layouts);
            else boxes.rebind(change,restore.layouts);
            if(!removed.paint.isEmpty() || !removed.layouts.isEmpty()) {
                if(history.size()>=64)history.removeFirst();
                history.append(std::move(removed));
            }
        }
        acknowledge(timeline,*current);
        return true;
    }
private:
    struct Removed {
        QString timeline;
        Snapshot before,after;
        MarkerPaintStore::Restored paint;
        MarkerBoxLayoutStore::Layouts layouts;
    };
    MarkerPaintStore &store;
    MarkerBoxSession &boxes;
    QHash<QString,Snapshot> snapshots;
    QList<Removed> history;
    Removed inverse(const QString &timeline,const Snapshot &before,const Snapshot &after) const {
        for(auto it=history.crbegin();it!=history.crend();++it)
            if(it->timeline==timeline && it->after==before && it->before==after)return *it;
        return {};
    }
};
}
