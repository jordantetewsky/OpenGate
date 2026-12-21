// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/timelineclipselection.h"
#include "../../core/nativeeditmenutarget.h"
#include <QApplication>
#include <QScrollBar>
#include <QSet>

namespace Unbound {
// Retains only live selected graphics objects in the admitted timeline. Native
// Move owns the edit transaction; this helper restores selection after release
// and follows moving clips horizontally when Fixed Playhead is disabled.
class TrackpadMoveSelection {
public:
    void capture(const QVector<TimelineClipSelection::Clip> &clips){
        clear();
        for(const auto &clip:clips){
            if(!clip.surface || !clip.object || !clip.selectedItem || !clip.surface->scene())continue;
            items.append({clip.surface,clip.selectedItem,clip.object,clip.surface->scene()});
        }
        follow=fixedAction && fixedAction->isCheckable() && !fixedAction->isChecked();
    }
    void refreshViewportPolicy(){
        fixedAction=nullptr;
        QSet<QAction *> candidates;
        for(auto *widget:QApplication::allWidgets())if(auto *menu=qobject_cast<QMenu *>(widget))
            if(nativeTimelineOptionsMenu(menu))for(auto *action:menu->actions())
                if(nativeEditActionLabel(action,"Fixed Playhead",true))candidates.insert(action);
        if(candidates.size()==1)fixedAction=*candidates.begin();
    }
    void reveal(int delta){
        if(!follow || !fixedAction || fixedAction->isChecked() || !delta)return;
        for(const auto &item:items){
            if(!valid(item))continue;
            auto *view=item.view.data();auto *bar=view->horizontalScrollBar();
            if(!bar || bar->minimum()==bar->maximum())continue;
            const auto bounds=view->mapFromScene(item.clip->sceneBoundingRect()).boundingRect();
            const int width=view->viewport()->width();
            const int shift=delta>0?std::max(0,bounds.right()-width+16):std::min(0,bounds.left()-16);
            if(shift)bar->setValue(bar->value()+shift);
        }
    }
    void restore(){
        // A changed timeline or selection of an unrelated clip belongs to the
        // user. Only restore surviving objects from this completed transaction.
        QSet<QGraphicsObject *> original;
        for(const auto &item:items)if(valid(item))original.insert(item.clip);
        for(const auto &item:items)if(valid(item))for(auto *selected:item.scene->selectedItems()){
            auto *clip=TimelineClipSelection::container(selected);
            if(clip && !original.contains(clip)){clear();return;}
        }
        for(const auto &item:items)if(valid(item) && !item.selected->isSelected() &&
            (item.selected->flags()&QGraphicsItem::ItemIsSelectable))item.selected->setSelected(true);
        clear();
    }
    void clear(){items.clear();follow=false;}
private:
    struct Item {QPointer<QGraphicsView> view;QPointer<QGraphicsObject> selected,clip;QPointer<QGraphicsScene> scene;};
    QList<Item> items;
    QPointer<QAction> fixedAction;
    bool follow=false;
    static bool valid(const Item &item){
        return item.view && item.view->isVisible() && item.selected && item.clip && item.scene &&
            item.view->scene()==item.scene && item.selected->scene()==item.scene && item.clip->scene()==item.scene;
    }

};
}
