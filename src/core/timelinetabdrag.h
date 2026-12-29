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
// Only a drop outside the strip may transfer a tab or move a pane.
class TimelineTabDrag : public QObject {
public:
    using Split=std::function<void(QTabBar *,int,QWidget *,DropPlacement)>;
    Split split;
    std::function<void(QTabBar *,int,QWidget *,int)> merge;
    std::function<void(QTabBar *,int,QPoint)> detachTab;
    std::function<QWidget *(QPoint)> viewerAt;
    std::function<void(QTabBar *,int)> loadSource;
    std::function<bool(QTabBar *,int)> canSplit;
    std::function<bool(QTabBar *,int)> canStartStack;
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
            if(tabBar->count()>1 && !split && !merge && !loadSource && !detachTab)return false;
            // Resolve installs the close and timeline menu as tab widgets.
            // Keep their entire hit areas native, including nested controls.
            for(auto side:{QTabBar::LeftSide,QTabBar::RightSide}) {
                auto *control=tabBar->tabButton(index,side);
                if(control && control->isVisible() && control->geometry().contains(mouse->pos()))return false;
            }
            for(auto *child=tabBar->childAt(mouse->pos());child && child!=tabBar;child=child->parentWidget())
                if(qobject_cast<QAbstractButton *>(child))return false;
            auto *owner=layout.owner();
            if(!owner)return false;
            auto *pane=static_cast<QWidget *>(tabBar);
            while(pane && layout.indexOf(pane)<0)pane=pane->parentWidget();
            if(!pane)return false;
            bar=tabBar;
            source=pane;
            tab=index;
            data=tabBar->tabData(index);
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
                if((mouse->globalPos()-origin).manhattanLength()<margin)return false;
                // A scrolling strip can extend beyond its viewport. Only the
                // visible portion belongs to native in-strip reordering.
                const auto strip=bar->visibleRegion().boundingRect();
                if(strip.adjusted(-margin,-margin,margin,margin).contains(mouse->pos()))return false;
                if(tab>=bar->count() || bar->tabData(tab)!=data) {
                    rejected=true;
                    return true;
                }
                starting=bar->count()==1 && layout.owner() && layout.owner()->count()==1 &&
                         canStartStack && canStartStack(bar,tab);
                transferable=bar->count()==1 || (split && (!canSplit || canSplit(bar,tab)));
                if(!transferable && !loadSource && !merge) {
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
            const auto at=mouse->globalPos();
            if(hit.target==destination && hit.drop.placement==placement && hit.insertion==insertion &&
               (hit.target || outside(at))) {
                const auto moving=source,anchor=destination;
                const auto edge=placement;
                const auto slot=insertion;
                const auto pressed=bar;
                const auto index=tab;
                const auto token=data;
                const bool shared=bar->count()>1;
                const bool canTransfer=transferable;
                QTimer::singleShot(0,this,[this,moving,anchor,edge,slot,pressed,index,token,at,shared,canTransfer]{
                    if(!moving || !pressed || layout.indexOf(moving)<0 ||
                       (pressed->count()>1)!=shared || !moving->isAncestorOf(pressed))return;
                    const int match=resolve(pressed,index,token);
                    if(match<0)return;
                    if(anchor && edge==DropPlacement::None) {
                        if(viewerAt && loadSource && viewerAt(at)==anchor)loadSource(pressed,match);
                    } else if(edge==DropPlacement::None) {
                        if(!canTransfer || !outside(at) || (viewerAt && viewerAt(at)))return;
                        if(!shared && layout.canDetach(moving))layout.detach(moving,at);
                        else if(detachTab)detachTab(pressed,match,at);
                    } else if(anchor && layout.indexOf(anchor)>=0) {
                        if(edge==DropPlacement::Tab && merge)merge(pressed,match,anchor,slot);
                        else if(!shared && moving!=anchor)layout.place(moving,anchor,edge);
                        else if(split)split(pressed,match,anchor,edge);
                    }
                });
            }
            cancel();
            // Release must still reach Resolve's tab bar to clear its press.
        }
        return false;
    }
private:
    struct Hit {QWidget *target=nullptr;DropSelection drop;int insertion=-1;};
    TimelineStackLayout &layout;
    QPointer<QTabBar> bar;
    QSet<QTabBar *> watched;
    int tab=-1;
    int insertion=-1;
    QVariant data;
    QPointer<QWidget> source,destination,overlay;
    QPoint origin;
    bool dragging=false;
    bool rejected=false;
    bool transferable=false;
    bool starting=false;
    DropPlacement placement=DropPlacement::None;
    static int resolve(QTabBar *bar,int index,const QVariant &token) {
        if(index>=0 && index<bar->count() && bar->tabData(index)==token)return index;
        if(!token.isValid())return -1;
        int match=-1;
        for(int i=0;i<bar->count();++i)if(bar->tabData(i)==token) {
            if(match>=0)return -1;
            match=i;
        }
        return match;
    }
    bool outside(QPoint global) const {
        auto *owner=layout.owner();
        if(!owner || !owner->isVisible())return false;
        if(QRect(owner->mapToGlobal({}),owner->size()).contains(global))return false;
        for(int i=0;i<owner->count();++i) {
            auto *pane=layout.paneAt(i);
            if(pane && pane->isVisible() && QRect(pane->mapToGlobal({}),pane->size()).contains(global))return false;
        }
        return true;
    }
    Hit stripTarget(QWidget *pane,QPoint global) const {
        for(auto *strip:watched) {
            if(!pane->isAncestorOf(strip) || !strip->isVisible() || !strip->isEnabled())continue;
            const auto local=strip->mapFromGlobal(global);
            const auto visible=strip->visibleRegion().boundingRect();
            if(visible.width()<3 || !visible.contains(local))continue;
            const int index=strip->tabAt(local);
            const auto bounds=strip->count()?strip->tabRect(index<0?strip->count()-1:index):visible;
            const bool after=index<0 || (local.x()>=bounds.center().x())!=strip->isRightToLeft();
            const int slot=index<0?strip->count():index+int(after);
            const int x=after!=strip->isRightToLeft()?bounds.right():bounds.left();
            const auto line=QRect(qBound(visible.left(),x-1,visible.right()-2),visible.top(),3,visible.height());
            return {pane,{DropPlacement::Tab,visible,line.translated(strip->mapToGlobal({}))},slot};
        }
        return {};
    }
    Hit targetAt(QPoint global) const {
        auto *owner=layout.owner();
        if(!owner || !source || layout.indexOf(source)<0)return {};
        for(int i=0;i<owner->count();++i) {
            auto *view=layout.paneAt(i);
            if(!view || (view==source && bar->count()==1 && !starting) || !view->isVisible())continue;
            const QRect frame(view->mapToGlobal({}),view->size());
            if(!frame.contains(global))continue;
            if(merge && source!=view) {
                const auto strip=stripTarget(view,global);
                if(strip.target)return strip;
            }
            const auto drop=selectPanelDrop(frame,global,view==destination?placement:DropPlacement::None);
            if(drop.placement==DropPlacement::None)return {};
            if(drop.placement==DropPlacement::Tab && (!merge || source==view))return {};
            if(!transferable && drop.placement!=DropPlacement::Tab)return {};
            return {view,drop};
        }
        if(viewerAt && loadSource)if(auto *viewer=viewerAt(global)) {
            const QRect rect(viewer->mapToGlobal({}),viewer->size());
            return {viewer,{DropPlacement::None,rect,rect}};
        }
        return {};
    }
    void preview(QPoint global) {
        const auto hit=targetAt(global);
        if(hit.target==destination && hit.drop.placement==placement && hit.insertion==insertion)return;
        destination=hit.target;
        placement=hit.drop.placement;
        insertion=hit.insertion;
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
        transferable=false;
        starting=false;
        if(overlay)overlay->hide();
        bar.clear();
        tab=-1;
        insertion=-1;
        data.clear();
        source.clear();
        destination.clear();
        placement=DropPlacement::None;
        dragging=false;
    }
};
}
