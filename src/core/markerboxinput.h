// SPDX-License-Identifier: MIT
#pragma once
#include "markerbox.h"
#include <QApplication>
#include <QPointer>

namespace Unbound {
// A native timeline surface can receive the press even when a child box
// painted the hit point. Keep that child as the recipient until release.
class MarkerBoxInput {
public:
    bool deliver(QWidget *surface,QWidget *receiver,QEvent *event) {
        const auto type=event->type();
        const bool start=type==QEvent::MouseButtonPress || type==QEvent::MouseButtonDblClick;
        if(!start && type!=QEvent::MouseButtonRelease && type!=QEvent::MouseMove)return false;
        if(receiver==grab) {
            if(type==QEvent::MouseButtonRelease)grab=nullptr;
            return false;
        }
        if(start)grab=nullptr;
        if(receiver!=surface && (!grab || !surface->isAncestorOf(receiver)))return false;
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(type==QEvent::MouseMove && mouse->buttons()==Qt::NoButton)grab=nullptr;
        if(start && receiver==surface) {
            auto *child=surface->childAt(surface->mapFromGlobal(mouse->globalPos()));
            for(auto *parent=child;parent && parent!=surface;parent=parent->parentWidget()) {
                if(dynamic_cast<MarkerBox *>(parent)) {
                    grab=child;
                    break;
                }
            }
        }
        if(!grab)return false;
        auto *target=grab.data();
        const auto global=mouse->globalPos();
        QMouseEvent mapped(type,target->mapFromGlobal(global),target->window()->mapFromGlobal(global),
                           global,mouse->button(),mouse->buttons(),mouse->modifiers(),mouse->source());
        QApplication::sendEvent(target,&mapped);
        event->accept();
        return true;
    }
private:
    QPointer<QWidget> grab;
};
}
