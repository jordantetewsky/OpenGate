// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include "../../core/timelinestacklayout.h"
#include <QAbstractButton>
#include <QTabBar>


namespace Unbound {
// Resolve 21.1.1 and 21.2.2 ARM64. The native tab menu and OnTabMenuChanged
// use the same timeline vector. A tab index is unrelated
// to that menu index. Read the live handles and let Resolve own the views.
class NativeTimelineTabs {
public:
    explicit NativeTimelineTabs(TimelineStackLayout &layout,const NativeTimelineTabAccess &access=native())
        :layout(layout),access(access) {}
    bool canSplit(QTabBar *bar,int index) const {
        return bar && bar->count()>1 && addButton(access.sequence(access.tabObject(bar,index)),bar);
    }
    static QUuid identity(QWidget *pane) {return native().identity(pane);}
    bool loadSource(QTabBar *bar,int index) {
        if(!bar || !bar->isVisible() || pending || layout.project().isNull() ||
           layout.project()!=access.project())return false;
        auto *tab=access.tabObject(bar,index);
        return tab && access.loadSource(tab);
    }
    void split(QTabBar *bar,int index,QWidget *anchor,DropPlacement edge,QPoint floating={}) {
        const auto tab=access.tabObject(bar,index);
        const auto id=access.sequence(tab);
        if(id.isNull() || !bar || bar->count()<2 || (!anchor && edge!=DropPlacement::None))return;
        start(id,bar,tab,anchor,edge,floating);
    }
    void merge(QTabBar *bar,int index,QWidget *anchor) {
        auto *tab=access.tabObject(bar,index);
        const auto id=access.sequence(tab);
        auto *owner=layout.owner();
        if(!owner || !anchor || !bar || pending || id.isNull() || !access.choices().contains(id) ||
           layout.indexOf(anchor)<0 || anchor->isAncestorOf(bar) || layout.project().isNull() ||
           access.project()!=layout.project())return;
        auto *target=strip(anchor);
        if(!target || !target->isVisible() || !target->isEnabled())return;
        Job job{owner,layout.project(),id,bar,tab,anchor,anchor,DropPlacement::Tab,{}};
        job.target=target;
        for(int i=0;i<target->count();++i) {
            auto *existing=access.tabObject(target,i);
            if(!existing || access.sequence(existing)==id)return;
            job.previous.insert(existing);
        }
        pending=std::move(job);
        if(!access.addTab(target))pending.reset();
    }
    void restore() {
        if(pending || attempted==layout.project() || !layout.owner())return;
        const auto missing=layout.missing();
        if(missing.isEmpty())return;
        const auto options=access.choices();
        for(const auto &id:missing)if(!options.contains(id))return;
        start(missing.first(),nullptr,nullptr,nullptr,DropPlacement::None);
        if(pending)attempted=layout.project();
    }
    // Called after native widget construction, never on mouse movement.
    bool settle() {
        if(!pending)return false;
        auto &job=*pending;
        auto *owner=layout.owner();
        if(!owner || job.owner!=owner || job.project!=layout.project() ||
           job.project!=access.project()) {
            pending.reset();
            return false;
        }
        if(!job.created) {
            for(int i=0;i<owner->count();++i) {
                auto *view=layout.paneAt(i);
                if(job.previous.contains(view))continue;
                if(job.created){pending.reset();return false;}
                job.created=view;
            }
        }
        if(!job.created || !job.created->isVisible())return false;
        if(!job.target)job.target=strip(job.created);
        if(!job.target)return false;
        if(!job.destination) {
            for(int i=0;i<job.target->count();++i) {
                auto *tab=access.tabObject(job.target,i);
                if(!tab || job.previous.contains(tab))continue;
                if(job.destination){pending.reset();return false;}
                job.destination=tab;
            }
        }
        if(!job.destination || access.tabObject(job.target,job.target->currentIndex())!=job.destination)return false;
        const auto current=access.identity(job.created);
        if(current!=job.id && !job.selected) {
            const auto index=access.choices().value(job.id,-1);
            if(index<0 || !access.sequence(job.destination).isNull())return false;
            job.selected=true;
            if(!access.select(job.destination,index))expire();
            return true;
        }
        if(current!=job.id || access.sequence(job.destination)!=job.id)return false;
        auto done=std::move(*pending);
        pending.reset();
        if(!done.tab && !done.bar && !done.anchor && done.edge==DropPlacement::None && done.floating.isNull()) {
            attempted={};
            return true;
        }
        if(!done.bar || !done.tab || access.sequence(done.tab)!=done.id)return false;
        for(int i=0;i<done.bar->count();++i) {
            if(access.tabObject(done.bar,i)!=done.tab)continue;
            if(done.edge==DropPlacement::None && !layout.detach(done.created,done.floating))return false;
            if(done.edge!=DropPlacement::None && done.edge!=DropPlacement::Tab &&
               !layout.place(done.created,done.anchor,done.edge))return false;
            // Close only the original tab, after the second scene is verified.
            if(done.bar && done.created && access.identity(done.created)==done.id && access.tabObject(done.bar,i)==done.tab) {
                if(done.bar->count()>1)done.bar->tabCloseRequested(i);
                else if(done.edge==DropPlacement::Tab)closePane(done.bar);
            }
            return true;
        }
        return false;
    }
    void cancel() {pending.reset();}
    void expire() {
        if(!pending)return;
        auto job=std::move(*pending);
        pending.reset();
        // Only remove the empty pane introduced by this request. A user can
        // select a different sequence while the host is still loading.
        if(!job.created || job.owner!=layout.owner() || job.project!=layout.project() ||
           job.project!=access.project())return;
        if(job.edge==DropPlacement::Tab) {
            if(job.target && job.destination && access.sequence(job.destination).isNull() &&
               access.tabObject(job.target,job.target->currentIndex())==job.destination)
                job.target->tabCloseRequested(job.target->currentIndex());
            return;
        }
        if(!access.identity(job.created).isNull())return;
        auto *close=job.created->findChild<QAbstractButton *>("btnCloseTimelineView");
        if(close && close->isVisible() && close->isEnabled())close->click();
    }
    bool busy() const {return pending.has_value();}
private:
    struct Job {
        QPointer<QSplitter> owner;
        QUuid project,id;
        QPointer<QTabBar> bar;
        QPointer<QObject> tab;
        QPointer<QWidget> anchor,created;
        DropPlacement edge;
        QSet<QObject *> previous;
        bool selected=false;
        QPointer<QTabBar> target{};
        QPointer<QObject> destination{};
        QPoint floating{};
    };
    TimelineStackLayout &layout;
    const NativeTimelineTabAccess &access;
    static const NativeTimelineTabAccess &native() {
        static const NativeTimelineTabAccess instance;
        return instance;
    }
    QUuid attempted;
    std::optional<Job> pending;
    static QTabBar *strip(QWidget *pane) {
        auto *bar=pane->findChild<QTabBar *>("UiQEditStackedTimelineActiveTabBar");
        if(bar)return bar;
        const auto bars=pane->findChildren<QTabBar *>();
        return bars.size()==1?bars.first():nullptr;
    }
    void closePane(QTabBar *bar) {
        for(int i=0;i<layout.owner()->count();++i) {
            auto *pane=layout.paneAt(i);
            if(!pane || !pane->isAncestorOf(bar))continue;
            if(!layout.dock(pane))return;
            auto *close=pane->findChild<QAbstractButton *>("btnCloseTimelineView");
            if(close && close->isEnabled() && close->isVisible())close->click();
            return;
        }
    }
    QAbstractButton *addButton(QUuid id,QTabBar *bar) const {
        auto *owner=layout.owner();
        if(id.isNull() || pending || !owner || !owner->isVisible() || layout.project().isNull() ||
           access.project()!=layout.project() || !access.choices().contains(id))return nullptr;
        auto *add=owner->findChild<QAbstractButton *>("btnAddNewTimelineView");
        if(!add || !add->isEnabled() || !add->isVisible())return nullptr;
        for(int i=0;i<owner->count();++i) {
            auto *view=layout.paneAt(i);
            if(!view || (access.identity(view)==id && (!bar || !view->isAncestorOf(bar))))return nullptr;
        }
        return add;
    }
    void start(QUuid id,QTabBar *bar,QObject *tab,QWidget *anchor,DropPlacement edge,QPoint floating={}) {
        auto *add=addButton(id,bar);
        if(!add)return;
        auto *owner=layout.owner();
        Job job{owner,layout.project(),id,bar,tab,anchor,nullptr,edge,{}};
        job.floating=floating;
        for(int i=0;i<owner->count();++i)job.previous.insert(layout.paneAt(i));
        pending=std::move(job);
        add->click();
    }
};
}
