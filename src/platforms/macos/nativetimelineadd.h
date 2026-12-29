// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include <utility>

namespace Unbound {
// When Resolve substitutes the active view for a new one, its entire strip
// can become Select Timeline. Recover only that exact failed add, using
// Resolve's tab commands and the original project sequence identities.
class NativeTimelineAdd {
public:
    explicit NativeTimelineAdd(const NativeTimelineTabAccess &access):access(access) {}
    void begin(QSplitter *owner) {
        original={};
        if(!owner || owner->count()!=1)return;
        auto *pane=owner->widget(0);
        if(!pane)return;
        auto *bar=access.strip(pane);
        if(!bar || !bar->isVisible() || bar->count()<1 || bar->currentIndex()<0)return;
        const auto project=access.project();
        if(project.isNull())return;
        QList<QUuid> ids;
        for(int i=0;i<bar->count();++i) {
            const auto id=access.sequence(access.tabObject(bar,i));
            if(id.isNull() || ids.contains(id))return;
            ids.append(id);
        }
        if(access.identity(pane)!=ids.at(bar->currentIndex()))return;
        original={owner,pane,bar,project,ids,bar->currentIndex()};
    }
    bool recover(QSplitter *owner) {
        const auto saved=std::exchange(original,{});
        if(!owner || owner!=saved.owner || !owner->isVisible() || owner->count()!=1 ||
           !saved.pane || saved.pane!=owner->widget(0) || !saved.bar ||
           saved.bar!=access.strip(saved.pane) || !saved.bar->isVisible() ||
           saved.project!=access.project() || !access.empty(saved.pane))return false;
        const auto choices=access.choices();
        for(const auto &id:saved.ids)if(!choices.contains(id))return false;
        if(!access.tabObject(saved.bar,0))return false;
        for(int i=0;i<saved.ids.size();++i) {
            if(!saved.bar || !saved.pane || saved.project!=access.project())return false;
            if(i) {
                if(saved.bar->count()!=i || !access.addTab(saved.bar) ||
                   !saved.bar || saved.bar->count()!=i+1 || saved.bar->currentIndex()!=i)return false;
            }
            auto *tab=access.tabObject(saved.bar,i);
            if(!tab || !access.sequence(tab).isNull() || !access.select(tab,choices.value(saved.ids[i])) ||
               !saved.bar || access.sequence(access.tabObject(saved.bar,i))!=saved.ids[i])return false;
        }
        if(!saved.pane || saved.project!=access.project())return false;
        const auto id=saved.ids.at(saved.active);
        if(saved.bar->currentIndex()==saved.active)return true;
        return access.activate(saved.bar,saved.active,id);
    }
private:
    struct Strip {
        QPointer<QSplitter> owner;
        QPointer<QWidget> pane;
        QPointer<QTabBar> bar;
        QUuid project;
        QList<QUuid> ids;
        int active=-1;
    };
    const NativeTimelineTabAccess &access;
    Strip original;
};
}
