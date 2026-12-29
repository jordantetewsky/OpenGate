// SPDX-License-Identifier: MIT
#pragma once
#include "rulermarkerchanges.h"
#include "markerpaintlayer.h"
#include <QSet>

namespace Unbound {
// The native commands can be invoked from a menu, a preset or a gesture.
// Keep frame membership independent of the physical keys and of ripple mode.
class RulerMarkerSelection {
public:
    enum class Direction {Forward,Backward};
    static std::optional<Direction> direction(const QString &sources) {
        const auto actions=sources.split(" | ");
        for(auto it=actions.crbegin();it!=actions.crend();++it) {
            const auto &source=*it;
            if(source=="timelineSelectClipsForwardSelectAllAfter" || source=="editSelectClipsSelectAllAfter")
                return Direction::Forward;
            if(source=="timelineSelectClipsBackwardSelectAllBefore" || source=="editSelectClipsSelectAllBefore")
                return Direction::Backward;
        }
        return {};
    }
    void select(const QString &sequence,Direction side,qint64 cursor,const QSet<qint64> &ruler) {
        timeline=sequence;
        frames.clear();
        for(auto frame:ruler)
            if((side==Direction::Forward)==(frame>=cursor))frames.insert(frame);
    }
    void clear() {timeline.clear();frames.clear();}
    void marquee(const QString &sequence,const MarkerPresentation &current,const QRectF &rectangle,bool extend) {
        if(!extend || !active(sequence))frames.clear();
        timeline=sequence;
        for(const auto &marker:current.markers) {
            if(!marker.anchor.clip.isEmpty() || marker.anchor.timeline!=sequence)continue;
            if(rectangle.intersects(marker.head) || rectangle.intersects(marker.visibleDuration))
                frames.insert(marker.anchor.frame);
        }
    }
    bool preview(const QString &sequence,const MarkerPresentation &current,const QRectF &rectangle,
                 const QSet<qint64> &initial) {
        const auto previous=frames;
        frames=initial;
        timeline=sequence;
        marquee(sequence,current,rectangle,true);
        return previous!=frames;
    }
    bool active(const QString &sequence) const {return !timeline.isEmpty() && sequence==timeline;}
    bool contains(const MarkerAnchor &anchor) const {
        return anchor.clip.isEmpty() && active(anchor.timeline) && frames.contains(anchor.frame);
    }
    void project(MarkerPresentation &current) const {
        for(auto &marker:current.markers)
            marker.selected=contains(marker.paintSource.value_or(marker.anchor));
    }
    bool toggle(const MarkerAnchor &anchor) {
        if(!anchor.valid() || !anchor.clip.isEmpty())return false;
        if(timeline.isEmpty())timeline=anchor.timeline;
        if(!active(anchor.timeline))return false;
        if(!frames.remove(anchor.frame))frames.insert(anchor.frame);
        return true;
    }
    bool replace(const MarkerAnchor &anchor) {
        if(!anchor.valid() || !anchor.clip.isEmpty())return false;
        clear();
        return toggle(anchor);
    }
    enum class Click {Unchanged,Changed,Consumed};
    Click press(const MarkerAnchor *marker,Qt::KeyboardModifiers modifiers,bool inTracks,bool selectedClip) {
        if(marker && marker->clip.isEmpty()) {
            if(modifiers==Qt::ShiftModifier && toggle(*marker))return Click::Consumed;
            if(modifiers==Qt::NoModifier && replace(*marker))return Click::Changed;
        } else if(modifiers==Qt::NoModifier && inTracks && !selectedClip && !frames.isEmpty()) {
            clear();
            return Click::Changed;
        }
        return Click::Unchanged;
    }
    void rebind(const QString &sequence,const RulerMarkerChanges &change) {
        if(!active(sequence))return;
        QSet<qint64> next;
        for(auto frame:frames)if(!change.removed.contains(frame))
            next.insert(change.moves.value(frame,frame));
        frames=std::move(next);
    }
    void relocate(const QString &sequence,const QSet<qint64> &from,qint64 delta) {
        if(!active(sequence))return;
        QSet<qint64> moved;
        for(auto frame:from)if(frames.remove(frame))moved.insert(frame+delta);
        frames.unite(moved);
    }
    enum class Drop {Rejected,Move,AlreadyMoved};
    static Drop drop(const QSet<qint64> &before,const QSet<qint64> &after,
                     const QSet<qint64> &selected,qint64 delta) {
        if(!canMove(before,selected,delta))return Drop::Rejected;
        if(before==after)return Drop::Move;
        auto expected=before;
        expected.subtract(selected);
        for(auto frame:selected)expected.insert(frame+delta);
        return expected==after?Drop::AlreadyMoved:Drop::Rejected;
    }
    static bool canMove(const QSet<qint64> &ruler,const QSet<qint64> &moving,qint64 delta) {
        if(moving.isEmpty() || !delta || delta<INT32_MIN || delta>INT32_MAX)return false;
        for(auto frame:moving) {
            if(frame<0 || frame>INT32_MAX || !ruler.contains(frame))return false;
            const auto destination=frame+delta;
            if(destination<0 || destination>INT32_MAX ||
               (ruler.contains(destination) && !moving.contains(destination)))return false;
        }
        return true;
    }
    const QSet<qint64> &selected() const {return frames;}
private:
    QString timeline;
    QSet<qint64> frames;
};
}
