// SPDX-License-Identifier: MIT
#pragma once
#include "timelinetrackheaderlayout.h"
#include <QGraphicsSimpleTextItem>
#include <QGraphicsTextItem>

namespace Unbound {
// Reserve space within the pinned header after the native track buttons and
// text. The caller keeps ownership of the Lane Color controls and their actions.
class TimelineLaneHeaderSpace {
  public:
    static QRect available(const TimelineTrackHeaderLayout &layout, QGraphicsObject *header,
                           double scale, QSize size) {
        if (!header || !layout.pinned || scale <= 0.) return {};
        for (const auto &row : layout.nativeHeaderRows) {
            if (row.header != header) continue;
            const auto top = row.viewportBounds.top();
            const auto bottom = qMin(row.viewportBounds.bottom(), layout.footer.top());
            const auto reserve = nativeContentBottom(*header) * layout.ratio;
            const QRect available = QRectF(8, (top + reserve) * scale + 4,
                layout.width * scale - 16, (bottom - top - reserve) * scale - 8).toAlignedRect();
            if (available.width() >= size.width() && available.height() >= size.height())
                return available;
        }
        return {};
    }

  private:
    static double nativeContentBottom(QGraphicsObject &header) {
        double bottom = 54.;
        for (auto item : header.childItems()) {
            if (!item->isVisible()) continue;
            const auto object = item->toGraphicsObject();
            if (qgraphicsitem_cast<QGraphicsTextItem *>(item) ||
                qgraphicsitem_cast<QGraphicsSimpleTextItem *>(item) ||
                (object && (object->inherits("UiTiTrackNameEditItem") || object->inherits("UiTiTrackLayerItem"))))
                bottom = qMax(bottom, item->mapRectToParent(item->boundingRect()).bottom());
        }
        return bottom;
    }
};
} // namespace Unbound
