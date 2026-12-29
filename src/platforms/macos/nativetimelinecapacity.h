// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelinetabaccess.h"
#include "../../core/nativerootlayout.h"
#include <QSplitter>
#include <utility>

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
        const auto nativeHeight=container->contentsRect().height()-toolbar->height();
        const auto available=owner->contentsRect().height();
        // The verified native budget reserves 173 px per view plus a
        // 21 px header allowance outside the splitter.
        constexpr int viewHeight=173,headerHeight=21;
        const int required=(owner->count()+1)*viewHeight+owner->count()*owner->handleWidth();
        const int nativeThreshold=required+headerHeight;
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
    QPointer<QWidget> container,toolbar;
    QList<QPointer<QAbstractButton>> adjusted;
};
}
