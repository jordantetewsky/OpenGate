// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsObject>
#include <QGraphicsView>

namespace Unbound {
// The native scene owns the needle, its frame, artwork and pointer handling.
// A guide or an edit boundary can have exactly the same geometry.
class TimelinePlayhead {
public:
    enum class Role { Program, Source, Parked };

    static bool isNeedle(const QGraphicsItem &item) {
        const auto *object=item.toGraphicsObject();
        return object && object->inherits("UiTiNeedleItem");
    }

    static bool visible(const QGraphicsView &view,const QGraphicsItem &item) {
        if(!view.isVisible() || !item.isVisible() || item.scene()!=view.scene())return false;
        const auto bounds=view.viewportTransform().mapRect(item.sceneBoundingRect());
        return bounds.intersects(QRectF(view.viewport()->rect()));
    }

    static QGraphicsItem *needle(const QList<QGraphicsItem *> &items,quintptr sceneItem=0) {
        // Some native needles have no Qt class name. Match the owner's
        // current item by identity without dereferencing a stored address.
        if(sceneItem)for(auto *item:items)if(quintptr(item)==sceneItem)return item;
        for(auto *item:items)if(isNeedle(*item))return item;
        return nullptr;
    }
};
}
