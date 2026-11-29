// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QObject>
#include <QWidget>
#include <functional>

namespace Unbound {
// Reports synchronous Qt input-context boundaries. The coordinator owns input
// cancellation; native page identification is supplied by the platform adapter.
// No polling, context snapshot, profile or physical ownership lives here.
class SpeedEditorInputBoundary : public QObject {
public:
    using Callback=std::function<void()>;
    using ContextSurface=std::function<bool(QObject *)>;
    SpeedEditorInputBoundary(QObject *parent,Callback changed,ContextSurface contextSurface={})
        :QObject(parent),changed(std::move(changed)),contextSurface(std::move(contextSurface)) {
        if(qApp)qApp->installEventFilter(this);
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        bool boundary=type==QEvent::ApplicationActivate || type==QEvent::ApplicationDeactivate;
        if(auto *widget=qobject_cast<QWidget *>(object)) {
            boundary=boundary || type==QEvent::FocusIn || type==QEvent::FocusOut ||
                type==QEvent::WindowActivate || type==QEvent::WindowDeactivate;
            if(type==QEvent::Show || type==QEvent::Hide || type==QEvent::Close) {
                boundary=boundary || (widget->isWindow() &&
                    (qobject_cast<QDialog *>(widget) || widget->isModal() || widget->windowType()==Qt::Popup)) ||
                    (contextSurface && contextSurface(object));
            }
        }
        if(boundary) {
            // Cancellation may process native callbacks and another focus
            // boundary. Every boundary must retire any intervening input.
            // Copy first: cancellation can also destroy this watcher.
            const auto callback=changed;
            if(callback)callback();
        }
        return false;
    }
private:
    Callback changed;ContextSurface contextSurface;
};
}
