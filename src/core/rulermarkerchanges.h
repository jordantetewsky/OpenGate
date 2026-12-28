// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QMap>
#include <QSet>
#include <QString>
#include <optional>

namespace Unbound {
// A snapshot describes a completed native edit. Positions are deliberately
// absent from the identity, including the timecode in Resolve's tooltip.
class RulerMarkerChanges {
public:
    struct Marker {
        QString name,notes,color;
        int duration=1;
        quintptr token=0;
        bool operator==(const Marker &other) const {
            return name==other.name && notes==other.notes && color==other.color && duration==other.duration;
        }
        friend uint qHash(const Marker &marker,uint seed=0) {
            seed=::qHash(marker.name,seed);
            seed=::qHash(marker.notes,seed);
            return ::qHash(marker.color,seed)^uint(marker.duration);
        }
    };
    using Snapshot=QMap<qint64,Marker>;
    using Moves=QHash<qint64,qint64>;
    Moves moves;
    QSet<qint64> removed,added;
    bool empty() const {return moves.isEmpty() && removed.isEmpty() && added.isEmpty();}
    static RulerMarkerChanges compare(const Snapshot &before,const Snapshot &after) {
        RulerMarkerChanges result;
        if(before==after)return result;
        QHash<Marker,QList<qint64>> oldGroups,newGroups;
        for(auto it=before.cbegin();it!=before.cend();++it) {
            result.removed.insert(it.key());
            oldGroups[it.value()].append(it.key());
        }
        for(auto it=after.cbegin();it!=after.cend();++it) {
            result.added.insert(it.key());
            newGroups[it.value()].append(it.key());
        }
        // Native identities disambiguate identical tags. A pointer is only
        // compared within the same payload and never persisted or dereferenced.
        for(auto group=oldGroups.cbegin();group!=oldGroups.cend();++group) {
            const auto dest=newGroups.value(group.key());
            if(dest.isEmpty())continue;
            QHash<quintptr,qint64> tokens;
            for(auto frame:dest) {
                const auto token=after[frame].token;
                if(token)tokens.insert(token,tokens.contains(token)?-1:frame);
            }
            for(auto frame:group.value()) {
                const auto token=before[frame].token;
                if(token && tokens.value(token,-1)>=0)result.match(frame,tokens.take(token));
            }
            QList<qint64> from,to;
            for(auto frame:group.value())if(result.removed.contains(frame))from.append(frame);
            for(auto frame:dest)if(result.added.contains(frame))to.append(frame);
            if(from.isEmpty() || from.size()!=to.size())continue;
            const auto delta=to.first()-from.first();
            bool uniform=true;
            for(int i=1;i<from.size();++i)if(to[i]-from[i]!=delta)uniform=false;
            if(uniform)for(int i=0;i<from.size();++i)result.match(from[i],to[i]);
        }
        // A name, note, color or duration edit at the same frame retains
        // ownership. A left-edge resize can also change frame and duration.
        for(auto frame:QSet<qint64>(result.removed))
            if(result.added.contains(frame))result.match(frame,frame);
        if(result.removed.size()==1 && result.added.size()==1) {
            const auto from=*result.removed.cbegin(),to=*result.added.cbegin();
            auto old=before[from];
            old.duration=after[to].duration;
            if(old==after[to] && (!old.name.isEmpty() || !old.notes.isEmpty()))result.match(from,to);
        }
        return result;
    }
private:
    void match(qint64 from,qint64 to) {
        removed.remove(from);
        added.remove(to);
        if(from!=to)moves.insert(from,to);
    }
};
}
