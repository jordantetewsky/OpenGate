// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/timelineclipselection.h"
#include "trackpadmoveviewport.h"
#include <QSet>

namespace Unbound {
// Retains live clip containers for one native Move transaction. Selection
// restoration is independent of the native viewport scrolling adapter.
class TrackpadMoveSelection {
public:
    void configureFollow(ClipMoveFollow value){followMode=value;}
    void capture(const QVector<TimelineClipSelection::Clip> &clips){
        clear();
        for(const auto &clip:clips){
            if(!clip.surface || !clip.object || !clip.surface->scene())continue;
            items.append({clip.surface,clip.timeline,clip.selectedItem,clip.object,clip.surface->scene()});
            auto *root=clip.timeline?clip.timeline.data():clip.surface.data();
            if(!timelineRoot)timelineRoot=root;
            else if(timelineRoot!=root)ambiguousTimeline=true;
        }
    }
    void reveal(int delta){
        if(delta)direction=delta>0?1:-1;
        if(!direction || ambiguousTimeline || followMode==ClipMoveFollow::Off)return;
        QGraphicsView *surface=nullptr,*timeline=nullptr;
        QRect bounds;
        for(const auto &item:items){
            if(!valid(item))continue;
            const auto rect=item.view->mapFromScene(item.clip->sceneBoundingRect()).boundingRect();
            if(!rect.isValid())continue;
            // A selection can span linked audio/video lanes. Choose its
            // leading edge once, avoiding multiple wheel events per update.
            if(!surface || (direction>0?rect.right()>bounds.right():rect.left()<bounds.left())) {
                surface=item.view;timeline=item.timeline;bounds=rect;
            }
        }
        if(surface)viewport.reveal(surface,timeline,bounds,direction,followMode);
    }
    bool deliveringWheel()const{return viewport.deliveringWheel();}
    void restore(){
        // A changed timeline or selection of an unrelated clip belongs to the
        // user. Only restore surviving objects from this completed transaction.
        QSet<QGraphicsObject *> original;
        for(const auto &item:items)if(valid(item))original.insert(item.clip);
        for(const auto &item:items)if(valid(item))for(auto *selected:item.scene->selectedItems()){
            auto *clip=TimelineClipSelection::container(selected);
            if(clip && !original.contains(clip)){clear();return;}
        }
        for(const auto &item:items)if(valid(item) && item.selected && item.selected->scene()==item.scene &&
            !item.selected->isSelected() && (item.selected->flags()&QGraphicsItem::ItemIsSelectable))item.selected->setSelected(true);
        clear();
    }
    void clear(){items.clear();viewport.reset();direction=0;timelineRoot=nullptr;ambiguousTimeline=false;}
private:
    struct Item {QPointer<QGraphicsView> view,timeline;QPointer<QGraphicsObject> selected,clip;QPointer<QGraphicsScene> scene;};
    QList<Item> items;
    TrackpadMoveViewport viewport;
    int direction=0;
    ClipMoveFollow followMode=ClipMoveFollow::Smooth;
    QPointer<QGraphicsView> timelineRoot;bool ambiguousTimeline=false;
    static bool valid(const Item &item){
        return item.view && item.view->isVisible() && item.clip && item.scene &&
            item.view->scene()==item.scene && item.clip->scene()==item.scene;
    }
};
}
