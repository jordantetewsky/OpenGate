// SPDX-License-Identifier: MIT
#pragma once
#include <QRect>
#include <QRegion>
#include <algorithm>
#include <limits>
#include <optional>
#include "markerline.h"

namespace Unbound {
// Place once in the visible track area. Prefer the requested anchor and
// move around selected clips only when a better clear position exists.
class ClipColorPlacement {
public:
    static QRect wheel(QRect area,MarkerLine::Placement mode,QPoint cursor,
                       std::optional<int> playhead,const QRegion &clips={}) {
        auto point=area.center();
        if(mode==MarkerLine::Cursor && area.contains(cursor))point=cursor;
        if(mode==MarkerLine::Playhead && playhead && *playhead>=area.left() && *playhead<=area.right()) {
            point.setX(*playhead);
            const int offset=qMin(292,qMin(area.width(),area.height()))/2+10;
            point.rx()+=point.x()<area.center().x()?offset:-offset;
        }
        return place(area,point,clips);
    }
    static QRect place(QRect area, QPoint anchor, const QRegion &clips) {
        const int inset = qMin(8, qMin(area.width(), area.height()) / 12);
        area.adjust(inset, inset, -inset, -inset);
        const int size = std::min({area.width(), area.height(), 292});
        if (size <= 0) return {};
        const auto centered = [&](QPoint at) {
            return QRect(qBound(area.left(), at.x()-(size-1)/2, area.right()-size+1),
                         qBound(area.top(), at.y()-(size-1)/2, area.bottom()-size+1), size, size);
        };
        auto best = centered(anchor);
        if (!clips.intersects(best)) return best;
        int distance = std::numeric_limits<int>::max();
        const auto consider = [&](QPoint point) {
            const auto candidate = centered(point);
            const auto score = (candidate.center()-anchor).manhattanLength();
            if (score < distance && !clips.intersects(candidate)) {
                distance = score;
                best = candidate;
            }
        };
        for (const auto &rect : clips) {
            if (!rect.intersects(centered(anchor))) continue;
            consider({anchor.x(), rect.top()-size/2-3});
            consider({anchor.x(), rect.bottom()+size/2+3});
            consider({rect.left()-size/2-3, anchor.y()});
            consider({rect.right()+size/2+3, anchor.y()});
        }
        consider({anchor.x(),area.top()});
        consider({anchor.x(),area.bottom()});
        return best;
    }
};
}
