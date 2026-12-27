// SPDX-License-Identifier: MIT
#pragma once
#include "markerframeaxis.h"
#include <QGraphicsObject>
#include <QPointer>
#include <QSet>
#include <QVector>
#include <utility>

namespace Unbound {
// Match live graphics items first. Resolve can replace them at drop, in
// which case only an unambiguous persistent identity can link the two.
class TimelineClipDisplacement {
public:
    struct Position {
        QPointer<QGraphicsObject> item;
        QString identity;
        QRectF bounds;
    };
    using Positions=QVector<Position>;
    TimelineClipDisplacement(Positions positions,MarkerFrameAxis axis)
        :before(std::move(positions)),axis(axis) {}
    bool valid() const {return !before.isEmpty() && axis.step>0;}
    std::optional<qint64> measure(const Positions &after,const MarkerFrameAxis &next) const {
        if(!valid() || after.size()!=before.size() || next.step<=0)return {};
        QSet<int> used;
        std::optional<qint64> delta;
        for(const auto &clip:before) {
            int index=-1;
            for(int i=0;i<after.size();++i) {
                if(clip.item && clip.item==after[i].item){index=i;break;}
            }
            if(index<0 && !clip.identity.isEmpty()) {
                for(int i=0;i<after.size();++i) {
                    if(clip.identity!=after[i].identity)continue;
                    if(index>=0)return {};
                    index=i;
                }
            }
            if(index<0 || used.contains(index))return {};
            used.insert(index);
            const auto &bounds=after[index].bounds;
            if(clip.bounds.isEmpty() || bounds.isEmpty())return {};
            const auto left=shift(clip.bounds.left(),bounds.left(),next);
            const auto right=shift(clip.bounds.right(),bounds.right(),next);
            if(!left || left!=right || (delta && delta!=left))return {};
            delta=left;
        }
        return delta;
    }
private:
    Positions before;
    MarkerFrameAxis axis;
    std::optional<qint64> shift(qreal from,qreal to,const MarkerFrameAxis &next) const {
        const auto start=axis.position(next.origin);
        if(!start || !std::isfinite(from) || !std::isfinite(to))return {};
        // Subtract the viewport pan before rounding. Rounding each endpoint
        // independently can turn a snapped move into a one-frame disagreement.
        const auto frames=(to-next.x)/next.step-(from-*start)/axis.step;
        if(!std::isfinite(frames) || qAbs(frames)>INT32_MAX)return {};
        return qRound64(frames);
    }
};
}
