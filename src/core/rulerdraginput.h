// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QMouseEvent>
#include <QPointer>
#include <QScopedValueRollback>
#include <QWidget>
#include <optional>

namespace Unbound {
// A ruler drag uses the selected clip as a proxy. A clip drag retains its
// physical pointer events. Both have a single release inside the transaction.
class RulerDragInput {
public:
    void begin(QWidget *surface,QMouseEvent &event,std::optional<QPoint> proxy={}) {
        receiver=surface;
        origin=event.pos();
        clipPress=proxy;
        modifiers=event.modifiers();
        started=false;
        offset=0;
        if(!proxy)forward(surface,event);
    }
    bool forwarding() const {return dispatching;}
    bool owns(QWidget *surface) const {return receiver && receiver==surface;}
    int preview() const {return started?offset:0;}
    bool motion(QWidget *surface,const QMouseEvent &event) {
        if(!owns(surface) || !(event.buttons()&Qt::LeftButton))return false;
        const auto travel=event.pos()-origin;
        modifiers=event.modifiers();
        if(!started) {
            if(travel.manhattanLength()<QApplication::startDragDistance())return clipPress.has_value();
            started=true;
            if(clipPress)send(QEvent::MouseButtonPress,*clipPress);
        }
        if(!receiver)return false;
        offset=travel.x();
        if(!clipPress)return false;
        send(QEvent::MouseMove,*clipPress+QPoint(offset,0));
        return true;
    }
    bool moved(const QMouseEvent &event) const {
        return started && (event.pos()-origin).manhattanLength()>=QApplication::startDragDistance();
    }
    void release(QMouseEvent &event) {
        if(!receiver)return;
        modifiers=event.modifiers();
        if(clipPress) {
            if(started)send(QEvent::MouseButtonRelease,*clipPress+QPoint(event.pos().x()-origin.x(),0));
        } else forward(receiver,event);
        receiver=nullptr;
    }
private:
    QPointer<QWidget> receiver;
    QPoint origin;
    Qt::KeyboardModifiers modifiers=Qt::NoModifier;
    std::optional<QPoint> clipPress;
    bool started=false,dispatching=false;
    int offset=0;
    void forward(QWidget *target,QMouseEvent &event) {
        QScopedValueRollback<bool> guard(dispatching,true);
        QApplication::sendEvent(target,&event);
    }
    void send(QEvent::Type type,QPoint global) {
        QMouseEvent event(type,receiver->mapFromGlobal(global),receiver->window()->mapFromGlobal(global),global,
                          type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                          type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,modifiers);
        forward(receiver,event);
    }
};
}
