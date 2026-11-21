// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativecontextpreview.h"
#include "speededitorprofile.h"
#include <QApplication>
#include <QPointer>
#include <QTimer>
#include <QWidget>
namespace Unbound {
// Owns live/manual preview selection. Polls only visible live previews and keeps
// the last meaningful native context while either customization tab has focus.
// Never changes native focus, assignments, profiles or command execution context.
class SpeedEditorContextPreview : public QObject {
public:
    using Context=NativeCommandIdentity::Context;
    using Snapshot=NativeContextPreview::Snapshot;
    explicit SpeedEditorContextPreview(QWidget *view,QWidget *focusSurface,NativeContextPreview::Provider provider)
        :QObject(view),view(view),surface(focusSurface?focusSurface:view),provider(std::move(provider)),live(bool(this->provider)) {
        setObjectName("openGateSpeedEditorContextPreview");timer.setInterval(250);
        connect(&timer,&QTimer::timeout,this,[this]{poll();});
        view->installEventFilter(this);
        if(qApp)connect(qApp,&QApplication::focusChanged,this,[this](QWidget *,QWidget *) {
            if(visibleLive())QTimer::singleShot(0,this,[this]{poll();});
        });
    }
    bool following() const {return live;}
    bool available() const {return bool(provider);}
    Context selected() const {return selection;}
    QString followLabel() const {
        if(!provider)return "Follow active panel — unavailable";
        return lastKnown?"Follow active panel — "+lastLive.active.label:"Follow active panel — waiting for focus";
    }
    QString explanation() const {
        if(!provider)return "Live native context is unavailable on this platform. Choose a context below.";
        if(!lastReason.isEmpty())return "Live context is unavailable. The preview retains its last context; choose a context below to inspect it manually.";
        return "Follow Resolve's active page or panel. While this editor has focus, keep the last workspace context. Choosing a context previews it without moving native focus.";
    }
    void seed(const Snapshot &snapshot) {
        if(!valid(snapshot))return;
        lastLive=snapshot;lastKnown=true;lastReason.clear();
        if(live)selection=snapshot.active;
        notify();
    }
    void chooseManual(Context context) {
        if(!context.id.isEmpty() && !SpeedEditorProfile::validContext(context.id))return;
        if(context.label.isEmpty())context.label=context.id.isEmpty()?QStringLiteral("Application"):context.id;
        ++choiceGeneration;live=false;selection=std::move(context);timer.stop();notify();
    }
    void follow() {
        if(!provider)return;
        ++choiceGeneration;live=true;if(lastKnown)selection=lastLive.active;
        updateTimer();const QPointer<SpeedEditorContextPreview> guard(this);notify();if(guard)poll();
    }
    void poll() {
        if(reading || !visibleLive() || insideEditor())return;
        reading=true;const auto generation=choiceGeneration;
        const auto read=provider;const QPointer<SpeedEditorContextPreview> guard(this);
        const auto snapshot=read();if(!guard)return;
        reading=false;
        // Native reads may process callbacks. A manual choice or newly focused
        // editor must win over the in-flight observation.
        if(generation!=choiceGeneration || !visibleLive() || insideEditor())return;
        if(!valid(snapshot)) {
            const auto reason=snapshot.reason.isEmpty()?QStringLiteral("native-context-unavailable"):snapshot.reason;
            if(reason!=lastReason){lastReason=reason;notify();}return;
        }
        if(!lastKnown || snapshot.active.id!=lastLive.active.id || snapshot.active.label!=lastLive.active.label || !lastReason.isEmpty())seed(snapshot);
    }
    std::function<void()> changed;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==view && (event->type()==QEvent::Show || event->type()==QEvent::Hide)) {
            updateTimer();if(event->type()==QEvent::Show)QTimer::singleShot(0,this,[this]{poll();});
        }
        return false;
    }
private:
    QPointer<QWidget> view,surface;
    NativeContextPreview::Provider provider;
    QTimer timer;
    bool live=false,lastKnown=false,reading=false;
    quint64 choiceGeneration=0;
    Context selection{{},"Application"};
    Snapshot lastLive;
    QString lastReason;
    static bool valid(const Snapshot &snapshot) {
        return snapshot.reason.isEmpty() && !snapshot.active.label.isEmpty() &&
            (snapshot.active.id.isEmpty() || SpeedEditorProfile::validContext(snapshot.active.id));
    }
    bool visibleLive() const {return live && provider && view && view->isVisible();}
    bool insideEditor() const {
        if(!surface)return false;
        const auto belongs=[&](QWidget *widget){return widget && (widget==surface || surface->isAncestorOf(widget));};
        return belongs(QApplication::focusWidget()) || belongs(QApplication::activePopupWidget());
    }
    void updateTimer() {if(visibleLive())timer.start();else timer.stop();}
    void notify() {const auto callback=changed;if(callback)callback();}
};
}
