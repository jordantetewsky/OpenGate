// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittiming.h"
#include "../../core/nativecommandactivity.h"
#include <QSplitter>
#include <QTabBar>
#include <utility>

namespace Unbound {
// Resolve draws the needle in each scene. A viewer switch can change the
// artwork without moving the item, so invalidate just the affected needles.
class NativeTimelinePlayheads : public QObject {
public:
    using Role=TimelinePlayhead::Role;
    using ResolveRole=std::function<std::optional<Role>(QGraphicsView *)>;
    std::function<QWidget *(int)> paneAt;
    std::function<void(QWidget *,QGraphicsView *,std::optional<Role>)> present;
    std::function<void()> settled;
    explicit NativeTimelinePlayheads(ResolveRole resolve=NativeEditTiming::role)
        :resolve(std::move(resolve)) {
        if(auto *activity=NativeCommandActivity::shared())
            subscription=activity->subscribe(this,[this](const QString &){refresh();});
    }
    ~NativeTimelinePlayheads() override {
        if(auto *activity=NativeCommandActivity::existing())activity->unsubscribe(subscription);
    }
    void attach(QSplitter *next) {
        if(owner!=next) {
            owner=next;
            visible.clear();
        }
        membershipDirty=true;
        refresh();
    }
    void watch(QTabBar *bar) {
        if(!bar || watched.contains(bar))return;
        watched.insert(bar);
        connect(bar,&QObject::destroyed,this,[this,bar]{watched.remove(bar);});
        const auto changed=[this](int){membershipDirty=true;schedule();};
        connect(bar,&QTabBar::currentChanged,this,changed);
        connect(bar,&QTabBar::tabBarClicked,this,changed);
    }
    void schedule() {
        if(queued)return;
        queued=true;
        QTimer::singleShot(0,this,[this]{queued=false;refresh();});
    }
    void refresh() {
        if(!owner || !owner->isVisible()) {
            visible.clear();
            return;
        }
        QHash<QGraphicsView *,State> next;
        bool changed=std::exchange(membershipDirty,false);
        for(int i=0;i<owner->count();++i) {
            auto *pane=paneAt?paneAt(i):owner->widget(i);
            if(!pane || !pane->isVisible())continue;
            for(auto *view:pane->findChildren<QGraphicsView *>("m_TiTimelineView")) {
                if(!view->isVisible() || !view->scene())continue;
                const auto role=resolve(view);
                if(present)present(pane,view,role);
                if(!role)continue;
                const auto prior=visible.value(view);
                next.insert(view,{view->scene(),*role});
                if(prior.scene==view->scene() && prior.role==*role)continue;
                changed=true;
                auto *needle=TimelinePlayhead::needle(view->items(view->viewport()->rect()));
                if(needle && TimelinePlayhead::visible(*view,*needle))needle->update();
            }
        }
        changed|=visible.size()!=next.size();
        visible=std::move(next);
        if(changed && settled)settled();
    }
private:
    struct State {
        QPointer<QGraphicsScene> scene;
        Role role=Role::Parked;
    };
    ResolveRole resolve;
    QPointer<QSplitter> owner;
    QHash<QGraphicsView *,State> visible;
    QSet<QTabBar *> watched;
    quint64 subscription=0;
    bool queued=false,membershipDirty=false;
};
}
