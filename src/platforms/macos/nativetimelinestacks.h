// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabs.h"
#include "nativetimelinecapacity.h"
#include "../../core/pagecontext.h"
#include "nativetimelineswitch.h"
#include "nativetimelineplayheads.h"
#include "../../core/timelinetabdrag.h"
#include "../../core/nativeeditmenutarget.h"
#include <QAbstractButton>
#include <QActionGroup>
#include <QGraphicsView>
#include <utility>

namespace Unbound {
// The same native stack lives inside Original Edit and the managed Timeline.
// Discover on widget creation/visibility changes. Never inspect paint events.
class NativeTimelineStacks : public QObject {
public:
    explicit NativeTimelineStacks(QObject *parent):QObject(parent) {
        playheads.paneAt=[this](int index){return layout.paneAt(index);};
        switching.changed=[this]{
            playheads.schedule();
            if(layout.owner() && layout.owner()->count()>1)layout.remember();
        };
        drag.viewerAt=[](QPoint at)->QWidget * {
            for(auto *widget=QApplication::widgetAt(at);widget;widget=widget->parentWidget()) {
                const auto name=widget->objectName();
                if(name=="widgetEditSourceTimelinePlayer" || name=="widgetEditSourcePlayer")return widget;
            }
            return nullptr;
        };
        drag.loadSource=[this](QTabBar *bar,int index){
            if(!QApplication::activeModalWidget() && tabs.loadSource(bar,index))playheads.schedule();
        };
        drag.canSplit=[this](QTabBar *bar,int index){return tabs.canSplit(bar,index);};
        drag.canStartStack=[this](QTabBar *bar,int index){return tabs.canStartStack(bar,index);};
        drag.split=[this](QTabBar *bar,int index,QWidget *anchor,DropPlacement edge){
            tabs.split(bar,index,anchor,edge);
            if(tabs.busy())schedule(false);
        };
        drag.merge=[this](QTabBar *bar,int index,QWidget *anchor,int insertion){
            tabs.merge(bar,index,anchor,insertion);
            if(tabs.busy())schedule(false);
        };
        drag.detachTab=[this](QTabBar *bar,int index,QPoint at){
            tabs.split(bar,index,nullptr,DropPlacement::None,at);
            if(tabs.busy())schedule(false);
        };
        deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,this,[this]{tabs.expire();});
        retry.setSingleShot(true);
        connect(&retry,&QTimer::timeout,this,[this]{if(tabs.busy())schedule(false);});
        qApp->installEventFilter(this);
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{capacity.release();layout.abandonForQuit();});
        for(auto *widget:QApplication::allWidgets())if(widget->objectName()=="timelineViewsSplitter")
            attach(qobject_cast<QSplitter *>(widget));
    }
    ~NativeTimelineStacks() override {if(qApp)qApp->removeEventFilter(this);}
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        if((type==QEvent::Resize && object==layout.owner()) ||
           (type==QEvent::EnabledChange && object->objectName()=="btnAddNewTimelineView")) {
            if(!capacityQueued) {
                capacityQueued=true;
                QTimer::singleShot(0,this,[this]{
                    capacityQueued=false;
                    refreshCapacity();
                });
            }
        }
        if(!tabs.busy() && (type==QEvent::MouseButtonDblClick || type==QEvent::MouseButtonPress) && object->isWidgetType())
            switching.observe(static_cast<QWidget *>(object),event);
        if(type==QEvent::MouseButtonRelease && layout.owner() && object->isWidgetType()) {
            auto *widget=static_cast<QWidget *>(object);
            if(layout.owner()->isAncestorOf(widget) || widget->window()->objectName()=="openGateFloatingTimeline")
                playheads.schedule();
        }
        if(type==QEvent::Hide && object==layout.owner()) {
            capacity.release();
            playheads.attach(nullptr);
            QTimer::singleShot(0,this,[this]{
                if(layout.owner() && !layout.owner()->isVisible())layout.suspendFloats();
            });
        }
        if(type==QEvent::Show && object->isWidgetType()) {
            if(auto *menu=qobject_cast<QMenu *>(object);menu && nativeTimelineOptionsMenu(menu))
                prepare(*menu);
        }
        if(type!=QEvent::Show && type!=QEvent::ChildRemoved && type!=QEvent::ChildAdded)return false;
        if(type!=QEvent::Show && object==layout.owner() && static_cast<QChildEvent *>(event)->child()->isWidgetType()) {
            schedule(type==QEvent::ChildRemoved);
            return false;
        }
        if(type!=QEvent::Show)return false;
        if(!object->isWidgetType())return false;
        if(object->objectName()=="timelineViewsSplitter")attach(qobject_cast<QSplitter *>(object));
        else if(object->inherits("UiTiTimelineTabBar") || object->objectName()=="m_TiTimelineView" ||
                object->objectName()=="btnAddNewTimelineView" || object->objectName()=="timelineTabsHolder") {
            auto *widget=qobject_cast<QWidget *>(object);
            for(auto *parent=widget;parent;parent=parent->parentWidget())
                if(parent->objectName()=="timelineViewsSplitter") {
                    attach(qobject_cast<QSplitter *>(parent));
                    break;
                }
        }
        return false;
    }
private:
    NativeTimelineTabAccess access;
    NativeTimelineCapacity capacity{access};
    TimelineStackLayout layout{[this](QWidget *pane){return access.identity(pane);}};
    TimelineTabDrag drag{layout};
    NativeTimelineTabs tabs{layout,access};
    NativeTimelineSwitch switching{layout,access};
    NativeTimelinePlayheads playheads;
    QTimer deadline;
    QTimer retry;
    QPointer<QSplitter> pending;
    bool queued=false,removedPane=false;
    bool capacityQueued=false;
    QPointer<QWidget> editPage;
    std::optional<Qt::Orientation> requested;
    void refreshCapacity() {
        auto *main=resolveMainWindow();
        if(!editPage || !main || !main->isAncestorOf(editPage))
            editPage=main?main->findChild<QWidget *>("WStackPage_Conform"):nullptr;
        capacity.update(layout.owner(),editPage);
    }
    void prepare(QMenu &menu) {
        auto *owner=layout.owner();
        if(!owner || !owner->isVisible())return;
        refreshCapacity();
        auto *add=owner->findChild<QAbstractButton *>("btnAddNewTimelineView");
        auto *choice=menu.findChild<QMenu *>("openGateTimelineArrangement",Qt::FindDirectChildrenOnly);
        if(!choice) {
            choice=menu.addMenu("Timeline Layout");
            choice->setObjectName("openGateTimelineArrangement");
            choice->setProperty("unboundOwnMenu",true);
            auto *group=new QActionGroup(choice);
            for(const auto orientation:{Qt::Vertical,Qt::Horizontal}) {
                auto *action=choice->addAction(orientation==Qt::Vertical?"Stacked":"Side by Side");
                action->setCheckable(true);
                group->addAction(action);
                connect(action,&QAction::triggered,this,[this,orientation]{
                    auto *splitter=layout.owner();
                    if(!splitter || !splitter->isVisible())return;
                    if(splitter->count()>1) {
                        layout.orient(orientation);
                        return;
                    }
                    auto *button=splitter->findChild<QAbstractButton *>("btnAddNewTimelineView");
                    if(!button || !button->isVisible() || !button->isEnabled())return;
                    requested=orientation;
                    button->click();
                    schedule(false);
                });
            }
        }
        choice->menuAction()->setEnabled(owner->count()>1 || (add && add->isVisible() && add->isEnabled()));
        choice->actions()[0]->setChecked(owner->count()>1 && owner->orientation()==Qt::Vertical);
        choice->actions()[1]->setChecked(owner->count()>1 && owner->orientation()==Qt::Horizontal);
    }
    void attach(QSplitter *splitter) {
        if(!splitter)return;
        pending=splitter;
        schedule(false);
    }
    void schedule(bool removed) {
        removedPane|=removed;
        if(queued)return;
        queued=true;
        QTimer::singleShot(0,this,[this]{
            queued=false;
            const bool removed=std::exchange(removedPane,false);
            if(!pending || !pending->isVisible())return;
            const auto project=MacNativeMarkerProject::current();
            if(project.isNull())return;
            const bool sameOwner=pending==layout.owner() && layout.project()==project;
            if(removed || !sameOwner)tabs.cancel();
            if(!sameOwner)capacity.release();
            layout.attach(pending,project);
            refreshCapacity();
            layout.settle(removed && sameOwner);
            if(requested && pending->count()>1) {
                layout.orient(*requested);
                requested.reset();
            }
            if(removed || !sameOwner)requested.reset();
            const bool advanced=tabs.settle();
            if(advanced)schedule(false);
            if(!removed && !requested && !tabs.busy())tabs.restore();
            if(tabs.busy()) {
                switching.cancel();
                if(!deadline.isActive())deadline.start(1500);
                if(!advanced && !retry.isActive())retry.start(35);
            } else {
                deadline.stop();
                retry.stop();
            }
            playheads.attach(pending);
            for(int i=0;i<pending->count();++i) {
                auto *pane=layout.paneAt(i);
                if(!pane)continue;
                if(pane->isVisible() && !tabs.busy())switching.refreshTitle(pane);
                for(auto *bar:pane->findChildren<QTabBar *>())
                    if(bar->inherits("UiTiTimelineTabBar") || bar->objectName()=="UiQEditStackedTimelineActiveSourceTimelineTabBar" ||
                       bar->objectName()=="UiQEditStackedTimelineActiveTabBar") {
                        drag.watch(bar);
                        playheads.watch(bar);
                    }
            }
        });
    }
};
}
