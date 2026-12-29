// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include "../../core/nativerootlayout.h"
#include <QSplitter>

namespace Unbound {
// 21.1.1 calculates the vertical budget using the original Edit container
// and toolbar. A managed Timeline can have a different, visible allocation.
// Keep Resolve's button and click handler, including its normal add logic.
class NativeTimelineCapacity {
public:
    explicit NativeTimelineCapacity(const NativeTimelineTabAccess &access):access(access) {}
    ~NativeTimelineCapacity() {release();}
    void release() {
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
        const auto containers=page->window()->findChildren<QWidget *>("frameEditPageWidgetsContainer");
        if(containers.size()!=1 || !NativeRootLayout::ownsOriginalLayoutWidget(containers.first(),page)) {
            release();
            return;
        }
        auto *timeline=owner->parentWidget();
        while(timeline && timeline->objectName()!="frameConformTimelines")timeline=timeline->parentWidget();
        if(!timeline) {
            release();
            return;
        }
        auto *toolbar=timeline->findChild<QWidget *>("frameEditToolbarTop");
        const auto nativeHeight=containers.first()->contentsRect().height()-(toolbar?toolbar->height():0);
        const auto available=owner->contentsRect().height();
        const int required=(owner->count()+1)*173+owner->count()*owner->handleWidth();
        const int nativeThreshold=required+21;
        if(nativeHeight>nativeThreshold || available<=required) {
            if(nativeHeight>nativeThreshold)adjusted.clear();
            else release();
            return;
        }
        for(int i=0;i<owner->count();++i) {
            auto *pane=owner->widget(i);
            if(!pane || !pane->isVisible() || !pane->isEnabled())continue;
            auto *button=pane->findChild<QAbstractButton *>("btnAddNewTimelineView");
            if(!button || !button->isVisible() || button->isEnabled() ||
               !button->testAttribute(Qt::WA_ForceDisabled) || !button->parentWidget()->isEnabled() ||
               !access.ownsAddView(pane,button))continue;
            if(!adjusted.contains(button))adjusted.append(button);
            button->setEnabled(true);
            logEvent("timeline.stack.capacity",{{"native_height",nativeHeight},
                     {"splitter_height",available},{"required",required},{"views",owner->count()}});
        }
    }
private:
    const NativeTimelineTabAccess &access;
    QList<QPointer<QAbstractButton>> adjusted;
};
}
