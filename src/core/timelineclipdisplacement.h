// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QString>
#include <optional>
#include <utility>

namespace Unbound {
// Compare the same document clips before and after Resolve's snapped drop.
// Selection and graphics items can change during the drop.
class TimelineClipDisplacement {
public:
    struct Span {qint64 start,duration; double startFraction,durationFraction;};
    using Positions=QHash<QString,Span>;
    explicit TimelineClipDisplacement(Positions positions):before(std::move(positions)) {}
    std::optional<qint64> measure(const Positions &after) const {
        if(before.isEmpty() || before.size()!=after.size())return {};
        std::optional<qint64> delta;
        for(auto it=before.cbegin();it!=before.cend();++it) {
            const auto next=after.constFind(it.key());
            if(next==after.cend() || next->duration!=it->duration ||
               next->durationFraction!=it->durationFraction || next->startFraction!=it->startFraction)return {};
            const auto shift=next->start-it->start;
            if(delta && *delta!=shift)return {};
            delta=shift;
        }
        return delta;
    }
private:
    Positions before;
};
}
