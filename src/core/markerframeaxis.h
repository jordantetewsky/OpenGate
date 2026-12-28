// SPDX-License-Identifier: MIT
#pragma once
#include <QtMath>
#include <optional>
#include <cmath>
#include <cstdint>

namespace Unbound {
// Geometry comes from the same presentation as the marker heads. Use an
// actual range or two distinct frames to measure the current zoom.
struct MarkerFrameAxis {
    qint64 origin=0;
    qreal x=0,step=0;
    bool valid=false;
    bool operator==(const MarkerFrameAxis &other) const {
        return valid==other.valid && origin==other.origin && x==other.x && step==other.step;
    }
    void observe(qint64 frame,qreal position,int frames=1,qreal width=0) {
        if(!valid) {
            origin=frame;
            x=position;
            valid=true;
        }
        if(frames>1 && width>0)step=width/(frames-1);
        else if(!step && frame!=origin)step=(position-x)/double(frame-origin);
    }
    std::optional<qreal> position(qint64 frame) const {
        if(!valid || (frame!=origin && step<=0))return {};
        return x+(frame-origin)*step;
    }
    std::optional<qint64> frame(qreal position) const {
        if(step<=0 || !std::isfinite(position))return {};
        // A point preview starts at the head's left edge. Near frame zero
        // that can fall before the first frame accepted by the layout store.
        const qreal value=origin+(position-x)/step;
        return qRound64(qBound<qreal>(0,value,INT32_MAX));
    }
};
}
