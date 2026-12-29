// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include "../../core/timelinestacklayout.h"
#include <QMouseEvent>
#include <QTimer>

namespace Unbound {
// Observe a Media Pool open after Resolve handles the double click. A timeline
// can change inside the existing view without emitting QTabBar::currentChanged.
class NativeTimelineSwitch : public QObject {
public:
    std::function<void()> changed;
    NativeTimelineSwitch(TimelineStackLayout &layout,const NativeTimelineTabAccess &access)
        :layout(layout),access(access) {
        timer.setSingleShot(true);
        connect(&timer,&QTimer::timeout,this,[this]{check();});
    }
    void observe(QWidget *widget,QEvent *event) {
        if(event->type()==QEvent::MouseButtonPress) {
            cancel();
            return;
        }
        if(event->type()!=QEvent::MouseButtonDblClick ||
           static_cast<QMouseEvent *>(event)->button()!=Qt::LeftButton)return;
        for(auto *parent=widget;parent;parent=parent->parentWidget()) {
            if(parent->objectName()!="frameEditPageMediaPool" &&
               !parent->inherits("UiMp::UiMediaPoolClipView"))continue;
            cancel();
            owner=layout.owner();
            project=layout.project();
            if(!owner || !owner->isVisible() || project.isNull())return;
            if(auto *pane=programPane())previous=access.identity(pane);
            timer.start(0);
            break;
        }
    }
    void cancel() {
        timer.stop();
        owner.clear();
        project={};
        previous={};
        attempts=0;
        dispatched=false;
    }
    bool refreshTitle(QWidget *pane) const {
        if(!pane || layout.indexOf(pane)<0 || layout.project().isNull() ||
           access.project()!=layout.project())return false;
        auto *bar=access.strip(pane);
        if(!bar || !bar->isVisible() || bar->currentIndex()<0)return false;
        const auto id=access.identity(pane);
        const int index=bar->currentIndex();
        if(id.isNull() || access.sequence(access.tabObject(bar,index))!=id)return false;
        const auto name=access.title(pane);
        if(name.isEmpty())return false;
        if(bar->tabText(index)!=name)bar->setTabText(index,name);
        return true;
    }
private:
    TimelineStackLayout &layout;
    const NativeTimelineTabAccess &access;
    QTimer timer;
    QPointer<QSplitter> owner;
    QUuid project;
    QUuid previous;
    int attempts=0;
    bool dispatched=false;

    QWidget *programPane() const {
        QWidget *program=nullptr;
        for(int i=0;i<owner->count();++i) {
            auto *pane=layout.paneAt(i);
            if(!pane || !pane->isVisible() || !access.program(pane))continue;
            if(program)return nullptr;
            program=pane;
        }
        return program;
    }
    void check() {
        if(!owner || owner!=layout.owner() || !owner->isVisible() ||
           layout.project()!=project || access.project()!=project ||
           QApplication::activeModalWidget()) {
            cancel();
            return;
        }
        if(auto *pane=programPane()) {
            const auto id=access.identity(pane);
            if(!id.isNull() && id!=previous && align(pane,id)) {
                cancel();
                if(changed)changed();
                return;
            }
        }
        // Bound the follow-up to this open. No polling during playback or drag.
        static constexpr int delays[]={65,130,260,520};
        if(owner && attempts<4)timer.start(delays[attempts++]);
        else cancel();
    }
    bool align(QWidget *pane,const QUuid &id) {
        QPointer<QTabBar> bar=access.strip(pane);
        if(!bar || !bar->isVisible() || !bar->isEnabled() || bar->currentIndex()<0)return false;
        const int current=bar->currentIndex();
        if(access.sequence(access.tabObject(bar,current))==id)return refreshTitle(pane);
        if(dispatched)return false;
        int matches=0;
        for(int i=0;i<bar->count();++i) {
            const auto tabId=access.sequence(access.tabObject(bar,i));
            if(tabId.isNull())return false;
            if(tabId==id)++matches;
        }
        if(matches>1 || (matches==0 && bar->count()>1))return false;
        QPointer<QWidget> guard=pane;
        dispatched=true;
        return access.synchronize(pane,bar,id,matches==1) && guard && bar && refreshTitle(guard);
    }
};
}
