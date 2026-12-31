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
    // A verified ruler supplies its own scale even with no visible items.
    // Individual marker handles must never recalibrate it during a pan.
    static MarkerFrameAxis ruler(qint64 frame,qreal position,qreal pixelsPerFrame) {
        MarkerFrameAxis axis;
        if(!qIsFinite(position) || !qIsFinite(pixelsPerFrame) || pixelsPerFrame<=0)return axis;
        axis.origin=frame;
        axis.x=position;
        axis.step=pixelsPerFrame;
        axis.valid=true;
        axis.baseline=INT64_MAX;
        return axis;
    }
    void observe(qint64 frame,qreal position,int frames=1,qreal width=0) {
        if(!qIsFinite(position) || baseline==INT64_MAX)return;
        if(!valid) {
            origin=frame;
            x=position;
            valid=true;
        }
        // At wide zooms a marker's handles can occupy more pixels than its
        // duration. Prefer the longest valid distance between actual starts
        // and never let a narrow range overwrite a better measurement.
        const auto distance=qAbs(frame-origin);
        if(distance>baseline) {
            const auto measured=(position-x)/double(frame-origin);
            if(measured>0 && qIsFinite(measured)) {
                baseline=distance;
                step=measured;
            }
        }
        if(frames>1 && width>0 && qIsFinite(width) &&
           (frames-1>baseline || (frame==origin && frames-1==baseline))) {
            baseline=frames-1;
            step=width/baseline;
        }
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
private:
    qint64 baseline=0;
};
}
