// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsObject>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QPointer>
#include <QSet>
namespace Unbound {
// Resolve selected native clip containers through the existing nested views.
// No assignment, paint, inspection, project persistence or command ownership.
class TimelineClipSelection {
public:
    // Project a nested track item through each native graphics proxy into the
    // sequence scene. Clip paint and marker paint share the same scroll offsets.
    static QRectF rootBounds(QGraphicsView *root,QGraphicsView *surface,QRectF bounds) {
        if(!root)return {};
        for(int depth=0;surface && depth<16;++depth) {
            if(surface->scene()==root->scene())return bounds;
            bounds=surface->viewportTransform().mapRect(bounds);
            QWidget *host=surface;
            while(host && !host->graphicsProxyWidget())host=host->parentWidget();
            if(!host)return {};
            auto *proxy=host->graphicsProxyWidget();
            bounds.translate(surface->viewport()->mapTo(host,QPoint()));
            bounds=proxy->mapRectToScene(bounds);
            if(proxy->scene()==root->scene())return bounds;
            const auto parents=proxy->scene()?proxy->scene()->views():QList<QGraphicsView *>();
            if(parents.size()!=1)return {};
            surface=parents.front();
        }
        return {};
    }
    struct Clip { QPointer<QGraphicsView> surface;QPointer<QGraphicsObject> object;QPointer<QGraphicsObject> selectedItem={}; QPointer<QGraphicsView> timeline={}; };
    static QGraphicsObject *container(QGraphicsItem *item) {
        for (auto p=item;p;p=p->parentItem())
            if (auto object=p->toGraphicsObject())
                if (object->inherits("UiTiClipContainer"))return object;
        return nullptr;
    }
    static QList<QGraphicsView *> views(QGraphicsView *root) {
        QList<QGraphicsView *> result,pending;
        if(root)pending.append(root);
        while(!pending.isEmpty()&&result.size()<32) {
            auto next=pending.takeFirst();
            if(!next||result.contains(next))continue;
            result.append(next);
            if(auto scene=next->scene())for(auto item:scene->items())
                if(auto proxy=qgraphicsitem_cast<QGraphicsProxyWidget *>(item))
                    if(auto nested=qobject_cast<QGraphicsView *>(proxy->widget()))pending.append(nested);
        }
        return result;
    }
    static QVector<Clip> selected(QGraphicsView *root) {
        QVector<Clip> result;QSet<QGraphicsObject *> seen;
        for(auto surface:views(root))if(surface->scene())
            for(auto item:surface->scene()->selectedItems())
                if(auto clip=container(item))if(!seen.contains(clip)) {
                    seen.insert(clip);result.append({surface,clip,item->toGraphicsObject(),root});
                }
        return result;
    }
};
}
