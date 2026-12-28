// SPDX-License-Identifier: MIT
#pragma once
#include "timelinestacklayout.h"
#include <QAbstractButton>
#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTabBar>

namespace Unbound {
// Let the original tab bar handle clicks, close, menus and in-strip reorder.
// A drag leaving the strip may position an existing single-tab stack.
class TimelineTabDrag : public QObject {
public:
    explicit TimelineTabDrag(TimelineStackLayout &layout):layout(layout) {}
    void watch(QTabBar *tabBar) {
        if(tabBar)tabBar->installEventFilter(this);
    }
    ~TimelineTabDrag() override {delete overlay.data();}
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        if(type!=QEvent::MouseButtonPress && (!bar || object!=bar))return false;
        auto *tabBar=static_cast<QTabBar *>(object);
        if(type==QEvent::MouseButtonPress) {
            cancel();
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(mouse->button()!=Qt::LeftButton || mouse->modifiers()!=Qt::NoModifier)return false;
            const int index=tabBar->tabAt(mouse->pos());
            if(index<0 || !tabBar->isTabEnabled(index) || tabBar->count()!=1)return false;
            for(auto *child=tabBar->childAt(mouse->pos());child && child!=tabBar;child=child->parentWidget())
                if(qobject_cast<QAbstractButton *>(child))return false;
            auto *owner=layout.owner();
            if(!owner || owner->count()<2)return false;
            auto *pane=static_cast<QWidget *>(tabBar);
            while(pane && pane->parentWidget()!=owner)pane=pane->parentWidget();
            if(!pane)return false;
            bar=tabBar;
            source=pane;
            origin=mouse->globalPos();
            return false;
        }

        if(type==QEvent::Hide || type==QEvent::UngrabMouse || type==QEvent::WindowDeactivate ||
           (type==QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key()==Qt::Key_Escape)) {
            cancel();
            return false;
        }
        if(type==QEvent::MouseMove) {
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(!(mouse->buttons()&Qt::LeftButton) || !source){cancel();return false;}
            if(!dragging) {
                const auto margin=QApplication::startDragDistance();
                if((mouse->globalPos()-origin).manhattanLength()<margin ||
                   bar->rect().adjusted(-margin,-margin,margin,margin).contains(mouse->pos()))return false;
                dragging=true;
            }
            preview(mouse->globalPos());
            return true;
        }
        if(type==QEvent::MouseButtonRelease) {
            const auto *mouse=static_cast<QMouseEvent *>(event);
            if(mouse->button()!=Qt::LeftButton)return false;
            if(!dragging){cancel();return false;}
            const auto hit=targetAt(mouse->globalPos());
            if(hit.target && hit.target==destination && hit.drop.placement==placement) {
                const auto moving=source,anchor=destination;
                const auto edge=placement;
                QTimer::singleShot(0,this,[this,moving,anchor,edge]{
                    if(moving && anchor)layout.place(moving,anchor,edge);
                });
            }
            cancel();
            // Release must still reach Resolve's tab bar to clear its press.
        }
        return false;
    }
private:
    struct Hit {QWidget *target=nullptr;DropSelection drop;};
    TimelineStackLayout &layout;
    QPointer<QTabBar> bar;
    QPointer<QWidget> source,destination,overlay;
    QPoint origin;
    bool dragging=false;
    DropPlacement placement=DropPlacement::None;
    Hit targetAt(QPoint global) const {
        auto *owner=layout.owner();
        if(!owner || !source || owner->indexOf(source)<0)return {};
        for(int i=0;i<owner->count();++i) {
            auto *view=owner->widget(i);
            if(view==source || !view->isVisible())continue;
            const QRect frame(view->mapToGlobal({}),view->size());
            if(!frame.contains(global))continue;
            const auto drop=selectPanelDrop(frame,global,view==destination?placement:DropPlacement::None);
            if(drop.placement==DropPlacement::Tab || drop.placement==DropPlacement::None)return {};
            return {view,drop};
        }
        return {};
    }
    void preview(QPoint global) {
        const auto hit=targetAt(global);
        if(hit.target==destination && hit.drop.placement==placement)return;
        destination=hit.target;
        placement=hit.drop.placement;
        if(!destination) {
            if(overlay)overlay->hide();
            return;
        }
        // A direct splitter child would become a third timeline pane.
        auto *owner=destination.data();
        if(!overlay || overlay->parentWidget()!=owner) {
            if(overlay)delete overlay.data();
            overlay=new QWidget(owner);
            overlay->setObjectName("openGateTimelineDropPreview");
            overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
            overlay->setFocusPolicy(Qt::NoFocus);
            overlay->setStyleSheet("background:rgba(80,140,210,45);border:2px solid #5099df;");
        }
        overlay->setGeometry(QRect(owner->mapFromGlobal(hit.drop.preview.topLeft()),hit.drop.preview.size()));
        overlay->show();
        overlay->raise();
    }
    void cancel() {
        if(overlay)overlay->hide();
        bar.clear();
        source.clear();
        destination.clear();
        placement=DropPlacement::None;
        dragging=false;
    }
};
}
