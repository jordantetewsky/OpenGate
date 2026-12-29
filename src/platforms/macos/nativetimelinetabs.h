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
    explicit NativeTimelineTabs(TimelineStackLayout &layout,const NativeTimelineTabAccess &access)
        :layout(layout),access(access) {}
    std::function<void(QUuid)> programTransferred;
    bool canSplit(QTabBar *bar,int index) const {
        return bar && bar->count()>1 && addButton(access.sequence(access.tabObject(bar,index)),bar);
    }
    bool canStartStack(QTabBar *bar,int index) const {
        auto *owner=layout.owner();
        if(!owner || owner->count()!=1 || !bar || bar->count()!=1 || index!=0 || !bar->isVisible())return false;
        auto *pane=layout.paneAt(0);
        if(!pane || !pane->isAncestorOf(bar))return false;
        const auto id=access.sequence(access.tabObject(bar,index));
        return !id.isNull() && access.identity(pane)==id && addButton(id,bar);
    }
    bool loadSource(QTabBar *bar,int index) {
        if(!bar || !bar->isVisible() || pending || layout.project().isNull() ||
           layout.project()!=access.project())return false;
        auto *tab=access.tabObject(bar,index);
        return tab && access.loadSource(tab);
    }
    void floatTab(QTabBar *bar,int index,QPoint at) {
        if(!bar || !layout.owner())return;
        if(bar->count()>1) {
            split(bar,index,nullptr,DropPlacement::None,at);
            return;
        }
        for(int i=0;i<layout.owner()->count();++i) {
            auto *pane=layout.paneAt(i);
            if(!pane || !pane->isAncestorOf(bar))continue;
            auto *tab=access.tabObject(bar,index);
            const auto id=access.sequence(tab);
            if(index==0 && !id.isNull() && access.identity(pane)==id && !layout.canDetach(pane))
                start(id,bar,tab,pane,DropPlacement::None,at,true);
            return;
        }
    }
    void split(QTabBar *bar,int index,QWidget *anchor,DropPlacement edge,QPoint floating={}) {
        const auto tab=access.tabObject(bar,index);
        const auto id=access.sequence(tab);
        if(id.isNull() || !bar || (!anchor && edge!=DropPlacement::None))return;
        if(bar->count()==1) {
            if(edge==DropPlacement::None || edge==DropPlacement::Tab || anchor!=layout.paneAt(0) ||
               !canStartStack(bar,index))return;
            // A lone tab keeps its original scene. Resolve supplies the other view.
            start(id,bar,tab,anchor,edge,{},true);
            return;
        }
        start(id,bar,tab,anchor,edge,floating);
    }
    void merge(QTabBar *bar,int index,QWidget *anchor,int insertion=-1) {
        auto *tab=access.tabObject(bar,index);
        const auto id=access.sequence(tab);
        auto *owner=layout.owner();
        if(!owner || !anchor || !bar || pending || id.isNull() || !access.choices().contains(id) ||
           layout.indexOf(anchor)<0 || anchor->isAncestorOf(bar) || layout.project().isNull() ||
           access.project()!=layout.project())return;
        auto *target=access.strip(anchor);
        if(!target || !target->isVisible() || !target->isEnabled())return;
        if(insertion>target->count())return;
        Job job{owner,layout.project(),id,bar,tab,anchor,anchor,DropPlacement::Tab,{}};
        job.target=target;
        job.program=wasProgram(bar,id);
        if(access.empty(anchor)) {
            job.destination=access.tabObject(target,0);
            job.reused=true;
            if(job.destination)pending=std::move(job);
            return;
        }
        for(int i=0;i<target->count();++i) {
            auto *existing=access.tabObject(target,i);
            if(!existing)return;
            if(access.sequence(existing)==id) {
                if(target->currentIndex()!=i)access.activate(target,i,id);
                return;
            }
            job.previous.insert(existing);
            if(i==insertion)job.before=existing;
        }
        pending=std::move(job);
        if(!access.addTab(target))pending.reset();
    }
    void restore() {
        if(pending || attempted==layout.project() || !layout.owner())return;
        const auto missing=layout.missing();
        if(missing.isEmpty())return;
        const auto options=access.choices();
        for(const auto &id:missing)if(!id.isNull() && !options.contains(id))return;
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
        if(job.id.isNull()) {
            if(!access.empty(job.created))return false;
            pending.reset();
            attempted={};
            return true;
        }
        if(job.firstSplit) {
            if(!job.anchor || !job.bar || job.bar->count()!=1 || owner->count()!=job.previous.size()+1 ||
               access.tabObject(job.bar,0)!=job.tab || access.sequence(job.tab)!=job.id ||
               access.identity(job.anchor)!=job.id) {
                pending.reset();
                return false;
            }
            const auto other=access.identity(job.created);
            if(other==job.id)return false;
            if(job.edge==DropPlacement::None) {
                if(!other.isNull() || !layout.detach(job.anchor,job.floating))return false;
            } else if(!layout.place(job.anchor,job.created,job.edge))return false;
            pending.reset();
            return true;
        }
        if(!job.target)job.target=access.strip(job.created);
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
        if(job.bar && job.tab && access.sequence(job.tab)!=job.id) {
            pending.reset();
            return false;
        }
        auto done=std::move(*pending);
        pending.reset();
        if(!done.tab && !done.bar && !done.anchor && done.edge==DropPlacement::None && done.floating.isNull()) {
            attempted={};
            return true;
        }
        if(!done.bar || !done.tab || access.sequence(done.tab)!=done.id)return false;
        if(done.edge==DropPlacement::Tab && done.before) {
            auto *strip=done.target.data();
            if(!strip)return false;
            for(int i=0;i<strip->count();++i) {
                if(access.tabObject(strip,i)!=done.before)continue;
                const int current=strip->currentIndex();
                if(current!=i)strip->moveTab(current,i<current?i:i-1);
                break;
            }
            if(!done.target || access.tabObject(done.target,done.target->currentIndex())!=done.destination ||
               !done.created || access.identity(done.created)!=done.id || !done.bar)return false;
        }
        for(int i=0;i<done.bar->count();++i) {
            if(access.tabObject(done.bar,i)!=done.tab)continue;
            if(done.edge==DropPlacement::None && !layout.detach(done.created,done.floating))return false;
            if(done.edge!=DropPlacement::None && done.edge!=DropPlacement::Tab &&
               !layout.place(done.created,done.anchor,done.edge))return false;
            // Close only the original tab, after the second scene is verified.
            if(done.bar && done.created && access.identity(done.created)==done.id && access.tabObject(done.bar,i)==done.tab) {
                if(done.bar->count()>1) {
                    if(!access.closeTab(done.bar,i,done.tab))return false;
                } else if(done.edge==DropPlacement::Tab) {
                    if(!closePane(done.bar))return false;
                }
                if(done.program && programTransferred)programTransferred(done.id);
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
            if(!job.reused && job.target && job.destination && access.sequence(job.destination).isNull() &&
               access.tabObject(job.target,job.target->currentIndex())==job.destination)
                access.closeTab(job.target,job.target->currentIndex(),job.destination);
            return;
        }
        if(job.firstSplit || !access.identity(job.created).isNull())return;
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
        bool firstSplit=false;
        QPointer<QObject> before{};
        bool program=false;
        bool reused=false;
    };
    TimelineStackLayout &layout;
    const NativeTimelineTabAccess &access;
    QUuid attempted;
    std::optional<Job> pending;
    bool wasProgram(QTabBar *bar,const QUuid &id) const {
        if(!bar || !layout.owner())return false;
        for(int i=0;i<layout.owner()->count();++i) {
            auto *pane=layout.paneAt(i);
            if(pane && pane->isAncestorOf(bar))
                return access.identity(pane)==id && access.role(pane)==TimelinePlayhead::Role::Program;
        }
        return false;
    }
    bool closePane(QTabBar *bar) {
        for(int i=0;i<layout.owner()->count();++i) {
            auto *pane=layout.paneAt(i);
            if(!pane || !pane->isAncestorOf(bar))continue;
            if(!layout.dock(pane))return false;
            auto *close=pane->findChild<QAbstractButton *>("btnCloseTimelineView");
            if(!close || !close->isEnabled() || !close->isVisible())return false;
            close->click();
            return true;
        }
        return false;
    }
    QAbstractButton *addButton(QUuid id,QTabBar *bar) const {
        auto *owner=layout.owner();
        if(pending || !owner || !owner->isVisible() || layout.project().isNull() ||
           access.project()!=layout.project() || (!id.isNull() && !access.choices().contains(id)))return nullptr;
        QAbstractButton *add=nullptr;
        for(int i=0;i<owner->count();++i) {
            auto *view=layout.paneAt(i);
            if(!view || (!id.isNull() && access.identity(view)==id && (!bar || !view->isAncestorOf(bar))))return nullptr;
            if(bar && !view->isAncestorOf(bar))continue;
            auto *button=view->findChild<QAbstractButton *>("btnAddNewTimelineView");
            if(button && button->isVisible() && button->isEnabled())add=button;
        }
        if(add)return add;
        for(auto *button:owner->findChildren<QAbstractButton *>("btnAddNewTimelineView"))
            if(button->isVisible() && button->isEnabled())return button;
        return nullptr;
    }
    void start(QUuid id,QTabBar *bar,QObject *tab,QWidget *anchor,DropPlacement edge,QPoint floating={},bool firstSplit=false) {
        auto *add=addButton(id,bar);
        if(!add)return;
        auto *owner=layout.owner();
        Job job{owner,layout.project(),id,bar,tab,anchor,nullptr,edge,{}};
        job.floating=floating;
        job.firstSplit=firstSplit;
        job.program=wasProgram(bar,id);
        for(int i=0;i<owner->count();++i)job.previous.insert(layout.paneAt(i));
        pending=std::move(job);
        add->click();
    }
};
}
