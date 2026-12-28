// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QByteArray>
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
        QByteArray payloadKey{};
        bool operator==(const Marker &other) const {
            return name==other.name && notes==other.notes && color==other.color &&
                   duration==other.duration && payloadKey==other.payloadKey;
        }
        friend uint qHash(const Marker &marker,uint seed=0) {
            seed=::qHash(marker.name,seed);
            seed=::qHash(marker.notes,seed);
            seed=::qHash(marker.color,seed);
            return ::qHash(marker.payloadKey,seed)^uint(marker.duration);
        }
    };
    using Snapshot=QMap<qint64,Marker>;
    using Moves=QHash<qint64,qint64>;
    Moves moves;
    QSet<qint64> removed,added;
    bool ambiguous=false;
    QSet<qint64> unresolved;
    bool empty() const {return !ambiguous && moves.isEmpty() && removed.isEmpty() && added.isEmpty();}
    static RulerMarkerChanges compare(const Snapshot &before,const Snapshot &after) {
        RulerMarkerChanges result;
        if(before==after) {
            bool same=true;
            for(auto it=before.cbegin();it!=before.cend();++it)
                if(it->token!=after[it.key()].token){same=false;break;}
            if(same)return result;
        }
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
            QSet<quintptr> duplicate;
            QSet<quintptr> seen;
            for(auto frame:group.value()) {
                const auto token=before[frame].token;
                if(token && seen.contains(token))duplicate.insert(token);
                seen.insert(token);
            }
            for(auto frame:dest) {
                const auto token=after[frame].token;
                if(token)tokens.insert(token,tokens.contains(token)?-1:frame);
            }
            for(auto frame:group.value()) {
                const auto token=before[frame].token;
                if(token && !duplicate.contains(token) && tokens.value(token,-1)>=0)result.match(frame,tokens.take(token));
            }
            QList<qint64> from,to;
            for(auto frame:group.value())if(result.removed.contains(frame))from.append(frame);
            for(auto frame:dest)if(result.added.contains(frame))to.append(frame);
            if(from.isEmpty() || to.isEmpty())continue;
            if(from.size()!=to.size()) {
                result.ambiguous=true;
                continue;
            }
            // A ripple may leave an earlier run untouched and translate the
            // remaining run by one displacement. Only accept ordered results
            // with a single nonzero displacement and at most one boundary.
            qint64 displacement=0,previous=0;
            int boundaries=0;
            for(int i=0;i<from.size();++i) {
                const auto delta=to[i]-from[i];
                if(i && previous!=delta)++boundaries;
                if(delta && displacement && displacement!=delta)result.ambiguous=true;
                if(delta)displacement=delta;
                previous=delta;
            }
            if(boundaries>1)result.ambiguous=true;
            if(!result.ambiguous)for(int i=0;i<from.size();++i)result.match(from[i],to[i]);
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
        if(result.ambiguous) {
            // A deferred edit must not lend an old position's decoration
            // to a different marker, including when the two ranges overlap.
            result.unresolved=result.removed+result.added;
            for(auto it=result.moves.cbegin();it!=result.moves.cend();++it) {
                result.unresolved.insert(it.key());
                result.unresolved.insert(it.value());
            }
            result.moves.clear();
            result.added.clear();
            result.removed.clear();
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
