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
// Only a drop outside the strip may move a pane or split a shared strip.
class TimelineTabDrag : public QObject {
public:
    using Split=std::function<void(QTabBar *,int,QWidget *,DropPlacement)>;
    Split split;
    std::function<bool(QTabBar *,int)> canSplit;
    explicit TimelineTabDrag(TimelineStackLayout &layout):layout(layout) {}
    void watch(QTabBar *tabBar) {
        if(!tabBar || watched.contains(tabBar))return;
        watched.insert(tabBar);
        tabBar->installEventFilter(this);
        connect(tabBar,&QObject::destroyed,this,[this,tabBar]{watched.remove(tabBar);});
        connect(tabBar,&QTabBar::tabMoved,this,[this,tabBar](int from,int to){
            if(bar!=tabBar || tab<0)return;
            if(tab==from)tab=to;
            else if(from<tab && to>=tab)--tab;
            else if(from>tab && to<=tab)++tab;
        });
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
            if(index<0 || !tabBar->isTabEnabled(index))return false;
            const bool shared=tabBar->count()>1;
            if(shared && !split)return false;
            for(auto *child=tabBar->childAt(mouse->pos());child && child!=tabBar;child=child->parentWidget())
                if(qobject_cast<QAbstractButton *>(child))return false;
            auto *owner=layout.owner();
            if(!owner || (!shared && owner->count()<2))return false;
            auto *pane=static_cast<QWidget *>(tabBar);
            while(pane && pane->parentWidget()!=owner)pane=pane->parentWidget();
            if(!pane)return false;
            bar=tabBar;
            source=pane;
            tab=shared?index:-1;
            data=shared?tabBar->tabData(index):QVariant{};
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
            if(rejected)return true;
            if(!dragging) {
                const auto margin=QApplication::startDragDistance();
                if((mouse->globalPos()-origin).manhattanLength()<margin ||
                   bar->rect().adjusted(-margin,-margin,margin,margin).contains(mouse->pos()))return false;
                if(tab>=0 && (tab>=bar->count() || bar->tabData(tab)!=data ||
                   (canSplit && !canSplit(bar,tab)))) {
                    rejected=true;
                    return true;
                }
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
                const auto pressed=bar;
                const auto index=tab;
                const auto token=data;
                QTimer::singleShot(0,this,[this,moving,anchor,edge,pressed,index,token]{
                    if(!moving || !anchor || !pressed || !layout.owner() ||
                       layout.owner()->indexOf(moving)<0 || layout.owner()->indexOf(anchor)<0)return;
                    if(index<0) {
                        if(pressed->count()==1)layout.place(moving,anchor,edge);
                    } else if(split && pressed->count()>1) {
                        if(index<pressed->count() && pressed->tabData(index)==token) {
                            split(pressed,index,anchor,edge);
                            return;
                        }
                        if(!token.isValid())return;
                        int match=-1;
                        for(int i=0;i<pressed->count();++i)if(pressed->tabData(i)==token) {
                            if(match>=0)return;
                            match=i;
                        }
                        if(match>=0)split(pressed,match,anchor,edge);
                    }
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
    QSet<QTabBar *> watched;
    int tab=-1;
    QVariant data;
    QPointer<QWidget> source,destination,overlay;
    QPoint origin;
    bool dragging=false;
    bool rejected=false;
    DropPlacement placement=DropPlacement::None;
    Hit targetAt(QPoint global) const {
        auto *owner=layout.owner();
        if(!owner || !source || owner->indexOf(source)<0)return {};
        for(int i=0;i<owner->count();++i) {
            auto *view=owner->widget(i);
            if((view==source && tab<0) || !view->isVisible())continue;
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
        rejected=false;
        if(overlay)overlay->hide();
        bar.clear();
        tab=-1;
        data.clear();
        source.clear();
        destination.clear();
        placement=DropPlacement::None;
        dragging=false;
    }
};
}
