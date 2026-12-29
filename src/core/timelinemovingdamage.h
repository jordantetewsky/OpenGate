// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsView>
#include <QHash>
#include "timelineplayhead.h"

namespace Unbound {
// The sequence can deliver a new cursor or guide position without the corresponding
// old viewport rectangle. Retain geometry only, never native item pointers.
class TimelineMovingDamage {
public:
    static bool isCursorCandidate(const QGraphicsView &view,const QGraphicsItem &item,
                                  bool allowShort = false) {
        if (!item.isVisible() || item.isWidget() ||
            item.flags().testFlag(QGraphicsItem::ItemHasNoContents)) return false;
        if (TimelinePlayhead::isNeedle(item)) return TimelinePlayhead::visible(view,item);
        const auto pixels=view.viewportTransform().mapRect(item.sceneBoundingRect());
        return pixels.width()>0 && pixels.width()<=32 &&
               pixels.height()>=(allowShort ? 80. : std::max(80.,view.viewport()->height()*.5));
    }
    void reset() { previous.clear(); }
    void observe(const QGraphicsView &view, const QList<QGraphicsItem *> &items,
                 QList<QRectF> &damage, bool detectMovement = false) {
        QHash<quintptr, QRectF> next;
        for (auto *item : items) {
            if (!isCursorCandidate(view,*item,detectMovement) && !isHorizontalGuide(view,*item)) continue;
            const auto rect = item->sceneBoundingRect();
            const auto key = quintptr(item);
            next.insert(key, rect);
            const auto old = previous.value(key);
            if (old == rect || (!detectMovement && damage.isEmpty())) continue;
            append(damage, old);
            append(damage, rect);
        }
        if (detectMovement || !damage.isEmpty())
            for (auto it = previous.cbegin(); it != previous.cend(); ++it)
                if (!next.contains(it.key())) append(damage, it.value());
        previous = std::move(next);
    }
private:
    static bool isHorizontalGuide(const QGraphicsView &view,const QGraphicsItem &item) {
        if(!item.isVisible() || item.isWidget() || item.flags().testFlag(QGraphicsItem::ItemHasNoContents))
            return false;
        const auto pixels=view.viewportTransform().mapRect(item.sceneBoundingRect());
        return pixels.height()>0 && pixels.height()<=4 && pixels.width()>=80;
    }
    static void append(QList<QRectF> &damage, const QRectF &bounds) {
        if (bounds.isEmpty()) return;
        for (const auto &rect : damage)
            if (rect.contains(bounds)) return;
        damage.append(bounds);
    }
    QHash<quintptr, QRectF> previous;
};
}
