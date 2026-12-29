// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QByteArray>
#include <QMap>
#include <QSet>
#include <QString>
#include <optional>
#include <algorithm>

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
    QSet<qint64> resized;
    bool ambiguous=false;
    QSet<qint64> unresolved;
    bool empty() const {return !ambiguous && moves.isEmpty() && removed.isEmpty() && added.isEmpty() && resized.isEmpty();}
    static RulerMarkerChanges compare(const Snapshot &before,const Snapshot &after) {
        RulerMarkerChanges result;
        if(before==after) {
            bool same=true;
            for(auto it=before.cbegin();it!=before.cend();++it)
                if(it->token!=after[it.key()].token){same=false;break;}
            if(same)return result;
        }
        QHash<Marker,QList<qint64>> oldGroups,newGroups;
        // Resolve may replace the native swatch, duration and text together.
        // A unique copied field is stronger evidence than those editable values.
        matchOwners(before,after,result,[](const Marker &marker){return marker.payloadKey;});
        matchOwners(before,after,result,[](const Marker &marker){return marker.token;});
        for(auto it=before.cbegin();it!=before.cend();++it) {
            if(result.moves.contains(it.key()))continue;
            result.removed.insert(it.key());
            oldGroups[it.value()].append(it.key());
        }
        QSet<qint64> matched;
        for(auto frame:result.moves)matched.insert(frame);
        for(auto it=after.cbegin();it!=after.cend();++it) {
            if(matched.contains(it.key()))continue;
            result.added.insert(it.key());
            newGroups[it.value()].append(it.key());
        }
        for(auto group=oldGroups.cbegin();group!=oldGroups.cend();++group) {
            const auto dest=newGroups.value(group.key());
            if(dest.isEmpty())continue;
            const auto &from=group.value();
            const auto &to=dest;
            if(from.size()!=to.size()) {
                // A paste can add an identical marker while the source stays
                // in place. Keep stationary owners before matching the rest.
                const QSet<qint64> stationary(to.cbegin(),to.cend());
                for(auto frame:from)if(stationary.contains(frame))result.match(frame,frame);
                if(std::any_of(from.cbegin(),from.cend(),[&](qint64 f){return result.removed.contains(f);}) &&
                   std::any_of(to.cbegin(),to.cend(),[&](qint64 f){return result.added.contains(f);}))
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
        // A copied tag can lose its native swatch as the edit is applied.
        // Match a unique textual owner when the duration or end is preserved.
        QHash<Marker,QList<qint64>> oldText,newText;
        const auto groupText=[](const Snapshot &snapshot,const QSet<qint64> &frames,auto &groups) {
            for(auto frame:frames) {
                auto marker=snapshot[frame];
                if(marker.name.isEmpty() && marker.notes.isEmpty() && marker.payloadKey.isEmpty())continue;
                marker.color.clear();
                marker.duration=1;
                groups[marker].append(frame);
            }
        };
        groupText(before,result.removed,oldText);
        groupText(after,result.added,newText);
        for(auto it=oldText.cbegin();it!=oldText.cend();++it) {
            const auto dest=newText.value(it.key());
            if(it->size()!=1 || dest.size()!=1)continue;
            const auto from=it->first(),to=dest.first();
            if(before[from].duration==after[to].duration ||
               from+before[from].duration==to+after[to].duration)result.match(from,to);
        }
        // A name, note, color or duration edit at the same frame retains
        // ownership. A left-edge resize can also change frame and duration.
        for(auto frame:QSet<qint64>(result.removed)) {
            if(!result.added.contains(frame))continue;
            const auto &old=before[frame];
            const auto &current=after[frame];
            if(old.duration!=current.duration && old.color!=current.color &&
               old.name==current.name && old.notes==current.notes && old.payloadKey==current.payloadKey)
                result.resized.insert(frame);
            result.match(frame,frame);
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
            result.resized.clear();
            result.added.clear();
            result.removed.clear();
        }
        return result;
    }
private:
    template<class Identity>
    static void matchOwners(const Snapshot &before,const Snapshot &after,RulerMarkerChanges &result,Identity identity) {
        using Key=decltype(identity(Marker{}));
        const auto unique=[&](const Snapshot &markers) {
            QHash<Key,qint64> positions;
            for(auto it=markers.cbegin();it!=markers.cend();++it) {
                const auto key=identity(it.value());
                if(key!=Key{})positions.insert(key,positions.contains(key)?-1:it.key());
            }
            return positions;
        };
        const auto sources=unique(before),targets=unique(after);
        QSet<qint64> occupied;
        for(auto frame:result.moves)occupied.insert(frame);
        for(auto it=sources.cbegin();it!=sources.cend();++it) {
            const auto from=it.value(),to=targets.value(it.key(),-1);
            if(from<0 || to<0 || from==to || result.moves.contains(from) || occupied.contains(to))continue;
            if(!before[from].payloadKey.isEmpty() && before[from].payloadKey!=after[to].payloadKey)continue;
            if(before[from].payloadKey.isEmpty() && (before[from].name!=after[to].name ||
               before[from].notes!=after[to].notes))continue;
            result.moves.insert(from,to);
        }
    }
    void match(qint64 from,qint64 to) {
        removed.remove(from);
        added.remove(to);
        if(from!=to)moves.insert(from,to);
    }
};
}
