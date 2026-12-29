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
    RulerMarkerChanges preview(const QString &timeline,const std::optional<Snapshot> &current) const {
        const auto baseline=snapshots.constFind(timeline);
        if(!current || baseline==snapshots.cend())return {};
        return RulerMarkerChanges::compare(*baseline,*current);
    }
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
        const auto restore=action==Action::Edit?Removed{}:inverse(timeline,before,*current);
        Removed removed;
        if(!transition(timeline,before,*current,restore,removed))return false;
        if(!removed.paint.isEmpty() || !removed.layouts.isEmpty()) {
            if(history.size()>=64)history.removeFirst();
            history.append(std::move(removed));
        }
        return true;
    }
    struct Removed {
        QString timeline;
        Snapshot before,after;
        MarkerPaintStore::Restored paint;
        MarkerBoxLayoutStore::Layouts layouts;
    };
    // Retained by one native custom action for the lifetime of its compound.
    // Undo can arrive before the native marker map itself has been restored.
    struct Transaction {
        QString timeline;
        Snapshot before,after;
        Removed forward,reverse;
        bool applied=false;
    };
    bool swap(Transaction &edit) {
        const auto &from=edit.applied?edit.after:edit.before;
        const auto &to=edit.applied?edit.before:edit.after;
        auto &removed=edit.applied?edit.reverse:edit.forward;
        const auto &restore=edit.applied?edit.forward:edit.reverse;
        if(!tracking(edit.timeline) || snapshots.value(edit.timeline)!=from)return false;
        if(!transition(edit.timeline,from,to,restore,removed))return false;
        edit.applied=!edit.applied;
        return true;
    }
private:
    bool transition(const QString &timeline,const Snapshot &before,const Snapshot &after,
                    const Removed &restore,Removed &removed) {
        if(boxes.timeline()!=timeline)return false;
        const auto change=RulerMarkerChanges::compare(before,after);
        if(change.ambiguous) {
            store.suppressRuler(timeline,change.unresolved);
            boxes.suppress(change.unresolved);
            return false;
        }
        store.suppressRuler(timeline,{});
        boxes.suppress({});
        if(!change.empty()) {
            Removed next{timeline,before,after,{},{}};
            for(auto frame:change.removed) {
                if(auto paint=store.find({timeline,{},frame}))next.paint.insert(frame,*paint);
                if(auto layout=boxes.layout(frame))next.layouts.insert(frame,*layout);
            }
            // Inverse metadata belongs only to markers recreated by this edit.
            MarkerPaintStore::Restored paints;
            MarkerBoxLayoutStore::Layouts layouts;
            for(auto frame:change.added) {
                if(restore.paint.contains(frame))paints.insert(frame,restore.paint[frame]);
                if(restore.layouts.contains(frame))layouts.insert(frame,restore.layouts[frame]);
            }
            if(!store.rebindRuler(timeline,change,paints,&after))return false;
            if(apply)apply(timeline,change,layouts);
            else boxes.rebind(change,layouts);
            removed=std::move(next);
        }
        acknowledge(timeline,after);
        return true;
    }
    MarkerPaintStore &store;
    MarkerBoxSession &boxes;
    QHash<QString,Snapshot> snapshots;
    QList<Removed> history;
    Removed inverse(const QString &timeline,const Snapshot &before,const Snapshot &after) const {
        for(auto it=history.crbegin();it!=history.crend();++it) {
            if(it->timeline!=timeline || it->after!=before)continue;
            if(it->before==after)return *it;
            // Resolve can recreate a deleted custom marker using a stock
            // swatch. Match the exact inverse except for that fallback.
            auto expected=it->before;
            auto restored=*it;
            for(auto paint=restored.paint.begin();paint!=restored.paint.end();++paint) {
                const auto frame=paint.key();
                if(paint->usesNativeHead() || before.contains(frame) || !expected.contains(frame) ||
                   !after.contains(frame) || after[frame].color.isEmpty())continue;
                expected[frame].color=after[frame].color;
                paint->native=after[frame].color;
            }
            if(expected==after)return restored;
        }
        return {};
    }
};
}
