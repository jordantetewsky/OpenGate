// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include "../../core/nativerootlayout.h"
#include <QSplitter>
#include <QTimer>
#include <QtMath>
#include <utility>

namespace Unbound {
// 21.1.1 calculates the vertical budget using the original Edit container
// and toolbar. A managed Timeline can have a different, visible allocation.
// Keep Resolve's button and click handler, including its normal add logic.
class NativeTimelineCapacity : public QObject {
public:
    explicit NativeTimelineCapacity(const NativeTimelineTabAccess &access):access(access) {}
    ~NativeTimelineCapacity() {release();}
    std::function<void(QSplitter *)> starting;
    std::function<void(QSplitter *)> finished;
    void release() {
        ++request;
        restoreHeight();
        for(const auto &connection:connections)disconnect(connection);
        connections.clear();
        observed.clear();
        splitter=nullptr;
        editPage=nullptr;
        const auto saved=std::exchange(adjusted,{});
        for(auto button:saved)if(button)button->setEnabled(false);
    }
    void update(QSplitter *owner,QWidget *page) {
        if(!owner || !page || !page->isVisible() || !owner->isVisible() ||
           !owner->isEnabled() || !NativeRootLayout::contains(page,owner) ||
           owner->objectName()!="timelineViewsSplitter" || owner->count()<1) {
            release();
            return;
        }
        // Divider motion only needs the two current extents. Repeat the
        // window-wide discovery when the original container changes owners.
        if(!container || !NativeRootLayout::ownsOriginalLayoutWidget(container,page)) {
            const auto containers=page->window()->findChildren<QWidget *>("frameEditPageWidgetsContainer");
            container=containers.size()==1?containers.first():nullptr;
        }
        if(!container || !NativeRootLayout::ownsOriginalLayoutWidget(container,page)) {
            release();
            return;
        }
        auto *timeline=owner->parentWidget();
        while(timeline && timeline->objectName()!="frameConformTimelines")timeline=timeline->parentWidget();
        if(!timeline) {
            release();
            return;
        }
        if(!toolbar || !timeline->isAncestorOf(toolbar))toolbar=timeline->findChild<QWidget *>("frameEditToolbarTop");
        if(!toolbar) {
            release();
            return;
        }
        if(splitter!=owner || editPage!=page) {
            release();
            splitter=owner;
            editPage=page;
        }
        const auto nativeHeight=container->contentsRect().height()-toolbar->height();
        const auto available=owner->contentsRect().height();
        // The verified native budget reserves 173 px per view plus a
        // 21 px header allowance outside the splitter.
        const int required=requiredHeight(*owner);
        if(available<=required) {
            release();
            return;
        }
        const bool parked=NativeRootLayout::ownsParkedWidget(container,page);
        const int nativeBudget=parked ? budget() : nativeHeight;
        const bool fitsNative=nativeBudget>required+headerHeight;
        if(fitsNative)adjusted.clear();
        for(int i=0;i<owner->count();++i) {
            auto *pane=owner->widget(i);
            if(!pane || !pane->isVisible() || !pane->isEnabled())continue;
            auto *button=pane->findChild<QAbstractButton *>("btnAddNewTimelineView");
            if(!button || !button->isVisible() || !button->parentWidget()->isEnabled() ||
               !access.ownsAddView(pane,button))continue;
            if(parked)observe(button);
            if(button->isEnabled() || fitsNative || !button->testAttribute(Qt::WA_ForceDisabled))continue;
            if(!adjusted.contains(button))adjusted.append(button);
            button->setEnabled(true);
            logEvent("timeline.stack.capacity",{{"native_height",nativeHeight},
                     {"splitter_height",available},{"required",required},{"views",owner->count()}});
        }
    }
private:
    static constexpr int headerHeight=21;
    static int requiredHeight(const QSplitter &owner) {
        return (owner.count()+1)*173+owner.count()*owner.handleWidth();
    }
    const NativeTimelineTabAccess &access;
    QPointer<QWidget> container,toolbar;
    QPointer<QSplitter> splitter;
    QPointer<QWidget> editPage;
    QList<QPointer<QAbstractButton>> adjusted;
    QList<QPointer<QAbstractButton>> observed;
    QList<QMetaObject::Connection> connections;
    QPointer<QWidget> resized;
    QSize previous,temporary;
    QPointer<QAbstractButton> released;
    bool clicked=false;
    int minimum=0;
    quint64 request=0;
    bool wasResized=false;
    int budget() const {
        return (container->contentsRect().height()-1)*3/4-toolbar->height();
    }
    int nativeCount() const {
        return access.nativeViewCount(splitter,container,toolbar).value_or(-1);
    }
    void observe(QAbstractButton *button) {
        if(observed.contains(button))return;
        observed.append(button);
        connections.append(connect(button,&QAbstractButton::clicked,this,[this,button]{
            if(released==button)clicked=true;
        }));
        // Qt emits released immediately before clicked, including click()
        // from the layout menu and tab drag. Resolve owns the clicked slot.
        connections.append(connect(button,&QAbstractButton::released,this,[this,button]{
            if(!splitter || !editPage || !container || !toolbar || !button->isEnabled() ||
               !button->isVisible() || !splitter->isVisible() || !editPage->isVisible() ||
               !NativeRootLayout::contains(editPage,splitter) ||
               !NativeRootLayout::ownsParkedWidget(container,editPage))return;
            const int available=splitter->contentsRect().height();
            if(available<=requiredHeight(*splitter) || resized || released)return;
            const auto ticket=++request;
            released=button;
            clicked=false;
            if(starting)starting(splitter);
            const int before=splitter->count();
            const int nativeBefore=nativeCount();
            // UiTlActAddRemoveTimelineView checks the original allocation
            // again. Its smaller layout mode uses 75% of the container.
            const int needed=qCeil((available+toolbar->height()+headerHeight)/.75)+1;
            const int height=container->contentsRect().height();
            const int target=container->height()+needed-height;
            if(height<needed && target<=container->maximumHeight()) {
                resized=container;
                previous=container->size();
                temporary=QSize(previous.width(),target);
                wasResized=container->testAttribute(Qt::WA_Resized);
                minimum=container->minimumHeight();
                // A native layout activation can otherwise replace a bare
                // resize with the parked allocation during the add action.
                container->setMinimumHeight(target);
                if(ticket!=request || !container || !toolbar || !splitter)return;
                container->resize(temporary);
                if(ticket!=request || !container || !toolbar || !splitter)return;
            }
            const int allocated=container->contentsRect().height();
            const int availableBudget=budget();
            // The native slot can queue work after released. Keep the
            // reservation through that turn, even for programmatic clicks.
            QTimer::singleShot(0,this,[this,ticket,before,nativeBefore,allocated,availableBudget]{
                if(ticket!=request)return;
                if(!clicked) {
                    restoreHeight();
                    return;
                }
                QTimer::singleShot(0,this,[this,ticket,before,nativeBefore,allocated,availableBudget]{
                    if(ticket!=request || !container || !toolbar || !splitter)return;
                    logEvent("timeline.stack.add",{{"views_before",before},{"views",splitter?splitter->count():0},
                             {"native_before",nativeBefore},{"native_after",nativeCount()},
                             {"temporary_height",allocated},{"budget",availableBudget}});
                    restoreHeight();
                    if(ticket==request && finished && splitter)finished(splitter);
                });
            });
        }));
    }
    void restoreHeight() {
        released=nullptr;
        auto widget=std::exchange(resized,{});
        if(!widget || widget->minimumHeight()!=temporary.height())return;
        const bool ours=widget->height()==temporary.height();
        widget->setMinimumHeight(minimum);
        if(!ours)return;
        widget->resize(widget->width(),previous.height());
        widget->setAttribute(Qt::WA_Resized,wasResized);
    }
};
}
