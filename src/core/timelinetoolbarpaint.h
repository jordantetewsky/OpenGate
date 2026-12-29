// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QTimer>
#include <QWidget>
#include <QWindow>

namespace Unbound {
// A native child can keep its former window coordinates after the toolbar
// changes host. Check the actual zoom subtree only on geometry transitions.
class TimelineToolbarPaint final : public QObject {
public:
    explicit TimelineToolbarPaint(QWidget *toolbar):QObject(toolbar),toolbar(toolbar) {
        connect(&refresh,&QTimer::timeout,this,[this]{align();});
        refresh.setSingleShot(true);
        toolbar->installEventFilter(this);
        refresh.start(0);
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        const auto type=event->type();
        if(type==QEvent::Move || type==QEvent::Resize || type==QEvent::Show ||
           type==QEvent::ParentChange || type==QEvent::LayoutRequest)
            if(!refresh.isActive())refresh.start(0);
        return false;
    }
private:
    QPointer<QWidget> toolbar,zoom;
    QTimer refresh;
    void align() {
        if(!toolbar || !toolbar->isVisible())return;
        if(!zoom || !toolbar->isAncestorOf(zoom)) {
            zoom=toolbar->findChild<QWidget *>("zoomPresetsWidget");
            if(!zoom)return;
            zoom->installEventFilter(this);
        }
        if(!zoom->isVisible())return;
        for(auto *child:zoom->findChildren<QWidget *>()) {
            if(!child->isVisible() || child->isWindow() || !child->windowHandle())continue;
            auto *parent=child->nativeParentWidget();
            auto *window=child->windowHandle();
            if(!parent || !parent->windowHandle() || window->parent()!=parent->windowHandle())continue;
            const auto expected=child->mapTo(parent,QPoint());
            if(window->position()!=expected)window->setPosition(expected);
        }
        zoom->update();
    }
};
}
