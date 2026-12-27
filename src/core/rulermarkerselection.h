// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaintstore.h"
#include <QSet>

namespace Unbound {
// The native commands can be invoked from a menu, a preset or a gesture.
// Keep frame membership independent of the physical keys and of ripple mode.
class RulerMarkerSelection {
public:
    enum class Direction {Forward,Backward};
    static std::optional<Direction> direction(const QString &sources) {
        for(const auto &source:sources.split(" | ")) {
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
    bool active(const QString &sequence) const {return !timeline.isEmpty() && sequence==timeline;}
    bool contains(const MarkerAnchor &anchor) const {
        return anchor.clip.isEmpty() && active(anchor.timeline) && frames.contains(anchor.frame);
    }
    bool toggle(const MarkerAnchor &anchor) {
        if(!active(anchor.timeline) || !anchor.clip.isEmpty())return false;
        if(!frames.remove(anchor.frame))frames.insert(anchor.frame);
        return true;
    }
    const QSet<qint64> &selected() const {return frames;}
private:
    QString timeline;
    QSet<qint64> frames;
};
}
