// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include "../../core/timelinestacklayout.h"
#include <QToolButton>
#include <QToolTip>
#include <QMouseEvent>
#include <utility>

namespace Unbound {
// Resolve owns both viewers. Remember only confirmed Program sequences.
// Reconcile after native tab changes, never from a playhead paint or a drag.
class NativeTimelineDestination : public QObject {
public:
    NativeTimelineDestination(TimelineStackLayout &layout,const NativeTimelineTabAccess &access)
        :layout(layout),access(access) {}
    std::function<void()> changed;
    void transferred(QUuid id) {moved=id;}
    void reconcile() {
        auto *owner=layout.owner();
        if(!owner || !owner->isVisible() || layout.project().isNull() ||
           layout.project()!=access.project() || QApplication::activeModalWidget())return;
        if(project!=layout.project() || splitter!=owner) {
            project=layout.project();
            splitter=owner;
            recent.clear();
            previous={};
            previousTab.clear();
            moved={};
        }
        QList<Choice> available;
        QUuid program;
        QPointer<QObject> programTab;
        QSet<QUuid> sources;
        bool previousOpen=false;
        for(int i=0;i<owner->count();++i) {
            auto *pane=layout.paneAt(i);
            if(!pane || !pane->isVisible())continue;
            const auto id=access.identity(pane);
            const auto role=access.role(pane);
            if(role==Role::Source)sources.insert(id);
            if(role==Role::Program)program=id;
            if(id==previous && !id.isNull())previousOpen=true;
            auto *bar=access.strip(pane);
            if(!bar || !bar->isVisible())continue;
            for(int j=0;j<bar->count();++j) {
                auto *tab=access.tabObject(bar,j);
                const auto tabId=access.sequence(tab);
                if(tabId.isNull())continue;
                if(tabId==previous || tab==previousTab)previousOpen=true;
                if(role==Role::Program && tabId==id)programTab=tab;
                if(role==Role::Parked && tabId==id)available.append({bar,j,tabId});
            }
        }
        for(const auto &id:sources)recent.removeAll(id);
        const auto wanted=std::exchange(moved,QUuid{});
        if(!wanted.isNull() && wanted!=program && !sources.contains(wanted)) {
            for(const auto &choice:available)if(choice.id==wanted) {
                if(access.activate(choice.bar,choice.index,wanted) && changed)changed();
                return;
            }
        }
        if(!previous.isNull() && !previousOpen && !sources.contains(previous)) {
            recent.removeAll(previous);
            previous={};
            previousTab.clear();
            for(const auto &id:recent) {
                if(id==program)break;
                for(const auto &choice:available) {
                    if(choice.id!=id || sources.contains(id))continue;
                    if(access.activate(choice.bar,choice.index,choice.id) && changed)changed();
                    return;
                }
            }
        }
        if(!program.isNull() && !sources.contains(program) && program!=previous) {
            recent.removeAll(program);
            recent.prepend(program);
            previous=program;
            previousTab=programTab;
        }
    }
    // Only intercept the native Insert action when a visible Source is the
    // sole loaded timeline. Leave ordinary editing and other actions alone.
    bool requestDestination(QObject *object,QEvent *event) const {
        QAction *action=nullptr;
        if(event->type()==QEvent::Shortcut)action=qobject_cast<QAction *>(object);
        if(event->type()==QEvent::MouseButtonRelease) {
            auto *button=qobject_cast<QToolButton *>(object);
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(button && mouse->button()==Qt::LeftButton && button->isDown() && button->rect().contains(mouse->pos()))
                action=button->defaultAction();
        }
        if(!action || action->objectName()!="editInsertOverwriteActionInsert")return false;
        auto *owner=layout.owner();
        if(!owner || !owner->isVisible() || layout.project().isNull() ||
           layout.project()!=access.project() || QApplication::activeModalWidget())return false;
        bool source=false;
        QWidget *empty=nullptr;
        for(int i=0;i<owner->count();++i) {
            auto *pane=layout.paneAt(i);
            if(!pane || !pane->isVisible())continue;
            if(access.identity(pane).isNull()){empty=pane;continue;}
            if(access.role(pane)!=Role::Source)return false;
            source=true;
        }
        if(!source)return false;
        if(auto *button=qobject_cast<QToolButton *>(object))button->setDown(false);
        if(auto *bar=empty?access.strip(empty):nullptr) {
            auto *menu=qobject_cast<QAbstractButton *>(bar->tabButton(bar->currentIndex(),QTabBar::RightSide));
            if(menu && menu->isVisible() && menu->isEnabled()) {
                QTimer::singleShot(0,menu,[menu]{menu->click();});
                return true;
            }
        }
        QToolTip::showText(owner->mapToGlobal({10,10}),"Select a Program timeline before inserting.",owner);
        return true;
    }
private:
    using Role=TimelinePlayhead::Role;
    struct Choice {QTabBar *bar;int index;QUuid id;};
    TimelineStackLayout &layout;
    const NativeTimelineTabAccess &access;
    QPointer<QSplitter> splitter;
    QPointer<QObject> previousTab;
    QUuid project,previous,moved;
    QList<QUuid> recent;
};
}
