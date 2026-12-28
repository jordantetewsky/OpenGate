// SPDX-License-Identifier: MIT
#pragma once
#include "markerbox.h"
#include <QApplication>
#include <QPointer>
#include <QScopedValueRollback>

namespace Unbound {
// A native timeline surface can receive the press even when a child box
// painted the hit point. Keep that child as the recipient until release.
class MarkerBoxInput final : public QObject {
public:
    // Both Edit layouts share one capture per presentation. Install after
    // the native router so Qt offers the physical event to the box first.
    static void attach(QWidget *surface) {
        for(auto *child:surface->children()) {
            if(auto *input=dynamic_cast<MarkerBoxInput *>(child)) {
                surface->installEventFilter(input);
                return;
            }
        }
        surface->installEventFilter(new MarkerBoxInput(surface));
    }
    static QWidget *hit(QWidget *surface,QPoint at) {
        auto *child=surface->childAt(at);
        for(auto *parent=child;parent && parent!=surface;parent=parent->parentWidget())
            if(dynamic_cast<MarkerBox *>(parent))return child;
        return nullptr;
    }
protected:
    bool eventFilter(QObject *receiver,QEvent *event) override {
        if(receiver!=surface || forwarding)return false;
        const auto type=event->type();
        if(type==QEvent::Hide || type==QEvent::UngrabMouse) {
            grab=nullptr;
            return false;
        }
        const bool start=type==QEvent::MouseButtonPress || type==QEvent::MouseButtonDblClick;
        if(!start && type!=QEvent::MouseButtonRelease && type!=QEvent::MouseMove)return false;
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(type==QEvent::MouseMove && mouse->buttons()==Qt::NoButton)grab=nullptr;
        if(start)grab=hit(surface,mouse->pos());
        if(!grab)return false;
        auto *target=grab.data();
        if(type==QEvent::MouseButtonRelease)grab=nullptr;
        const auto global=surface->mapToGlobal(mouse->pos());
        QMouseEvent mapped(type,target->mapFromGlobal(global),target->window()->mapFromGlobal(global),
                           global,mouse->button(),mouse->buttons(),mouse->modifiers(),mouse->source());
        QScopedValueRollback<bool> guard(forwarding,true);
        QApplication::sendEvent(target,&mapped);
        event->accept();
        return true;
    }
private:
    explicit MarkerBoxInput(QWidget *surface):QObject(surface),surface(surface) {}
    QWidget *surface;
    QPointer<QWidget> grab;
    bool forwarding=false;
};
}
