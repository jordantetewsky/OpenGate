// SPDX-License-Identifier: MIT
#pragma once
#include <QLayout>
#include <QWidget>
#include "../platform/nativewindowcontract.h"
namespace Unbound {
// The workspace already lays out its visible bands. Use its actual content
// rectangle rather than reconstructing screen-wide gates or native constraints.
inline QRect workspaceViewportBounds(QWidget *owner,QWidget *nativeBody=nullptr) {
    if(!owner || !owner->isVisible())return {};
    if(nativeBody && nativeBody->window()==owner && nativeBody->isVisible()) {
        auto content=workspaceViewportBounds(nativeBody);
        if(content.isEmpty())content=QRect(nativeBody->mapToGlobal(QPoint()),nativeBody->size());
        // Resolve's project strip can be a sibling of the entire page stack.
        // The page layout alone then includes the title bar in its client area.
        const int safeTop=nativeBody->mapToGlobal(QPoint(0,nativeWorkspaceTopInset(nativeBody))).y();
        content.setTop(qMax(content.top(),safeTop));
        return content;
    }
    auto layout=owner->layout();if(!layout)return {};
    QRect content;
    for(int i=0;i<layout->count();++i) {
        auto item=layout->itemAt(i);auto widget=item->widget();
        if(widget) {
            const auto name=widget->objectName();
            if(!widget->isVisibleTo(owner) || name.startsWith("unboundAttachedAccessory_") ||
                name=="openGateNativeFooterMirror")continue;
        } else if(!item->layout())continue;
        content=content.united(item->geometry());
    }
    content=content.intersected(owner->contentsRect());
    return content.isEmpty()?QRect():QRect(owner->mapToGlobal(content.topLeft()),content.size());
}
// Include vacant space in a native page, not just the union of its visible
// children. The page's actual layout margins reserve the title/header region.
inline QRect nativeWorkspaceDockBounds(QWidget *page) {
    if(!page || !page->isVisible() || !page->layout())return {};
    const auto margins=page->layout()->contentsMargins();
    auto content=page->contentsRect().adjusted(margins.left(),margins.top(),-margins.right(),-margins.bottom());
    for(int i=0;i<page->layout()->count();++i) {
        auto widget=page->layout()->itemAt(i)->widget();
        if(!widget || !widget->isVisibleTo(page))continue;
        const auto name=widget->objectName();
        if(name.startsWith("unboundAttachedAccessory_") || name=="openGateNativeFooterMirror" ||
           name=="m_PageSwitcherContainer") {
            const auto band=widget->geometry();
            if(band.center().y()<=content.center().y())content.setTop(qMax(content.top(),band.bottom()+1));
            else content.setBottom(qMin(content.bottom(),band.top()-1));
        }
    }
    return content.isEmpty()?QRect():QRect(page->mapToGlobal(content.topLeft()),content.size());
}
}
