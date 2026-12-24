// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsView>
#include <QHash>

namespace Unbound {
// The sequence can deliver a new cursor position without the corresponding
// old viewport rectangle. Retain geometry only, never native item pointers.
class TimelineMovingDamage {
public:
    void reset() { previous.clear(); }
    void observe(const QGraphicsView &view, const QList<QGraphicsItem *> &items,
                 QList<QRectF> &damage) {
        const auto height = view.viewport()->height();
        const auto transform = view.viewportTransform();
        QHash<quintptr, QRectF> next;
        for (auto *item : items) {
            if (!item->isVisible() || item->isWidget() ||
                item->flags().testFlag(QGraphicsItem::ItemHasNoContents)) continue;
            const auto rect = item->sceneBoundingRect();
            const auto pixels = transform.mapRect(rect);
            if (pixels.width() <= 0 || pixels.width() > 32 ||
                pixels.height() < std::max(80., height * .5)) continue;
            const auto key = quintptr(item);
            next.insert(key, rect);
            const auto old = previous.value(key);
            if (old == rect || damage.isEmpty()) continue;
            append(damage, old);
            append(damage, rect);
        }
        if (!damage.isEmpty())
            for (auto it = previous.cbegin(); it != previous.cend(); ++it)
                if (!next.contains(it.key())) append(damage, it.value());
        previous = std::move(next);
    }
private:
    static void append(QList<QRectF> &damage, const QRectF &bounds) {
        if (bounds.isEmpty()) return;
        for (const auto &rect : damage)
            if (rect.contains(bounds)) return;
        damage.append(bounds);
    }
    QHash<quintptr, QRectF> previous;
};
}
