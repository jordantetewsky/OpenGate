// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/timelinecontentviewport.h"
#include "../../core/timelineclipselection.h"

namespace Unbound {
// Translate the visible timeline point through the same presentation as mouse
// input, then follow Resolve's nested graphics views to the native clip.
class TrackpadClipDragTarget {
public:
    static QWidget *surface(QWidget *widget, QPoint global, bool requireClip,
                            const QVector<TimelineClipSelection::Clip> *selection=nullptr) {
        for(auto *parent=widget;parent;parent=parent->parentWidget()) {
            if(parent->objectName()=="openGateTimelineContentLayer") {
                auto *host=dynamic_cast<TimelineContentViewport *>(parent->parentWidget());
                if(!host)return nullptr;
                const auto point=host->nativePoint(parent->mapFromGlobal(global)).toPoint();
                return !requireClip || hit(host->nativeView(),point,selection) ? parent : nullptr;
            }
            if(parent->objectName()=="m_TiTimelineView") {
                auto *view=qobject_cast<QGraphicsView *>(parent);
                if(!view)return nullptr;
                auto *viewport=view->viewport();
                return !requireClip || hit(view,viewport->mapFromGlobal(global),selection) ? viewport : nullptr;
            }
            if(!requireClip && parent->objectName()=="frameTimelineTracksContainer")return parent;
        }
        return nullptr;
    }
private:
    static bool hit(QGraphicsView *view, QPoint point, const QVector<TimelineClipSelection::Clip> *selection) {
        for(int depth=0;view && depth<8;++depth) {
            if(!view->viewport()->rect().contains(point))return false;
            auto *item=view->itemAt(point);
            if(auto *clip=TimelineClipSelection::container(item)) {
                if(!selection)return true;
                for(const auto &selected:*selection)if(selected.object==clip)return true;
                return false;
            }
            auto *proxy=qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
            if(!proxy)return false;
            auto *nested=qobject_cast<QGraphicsView *>(proxy->widget());
            if(!nested)return false;
            const auto local=proxy->mapFromScene(view->mapToScene(point)).toPoint();
            point=nested->viewport()->mapFrom(nested,local);
            view=nested;
        }
        return false;
    }
};
}
