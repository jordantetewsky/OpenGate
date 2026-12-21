// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadhardware.h"
#include "trackpadjogdelivery.h"
#include "trackpadcommandrouter.h"
#include "../../core/trackpadpreferences.h"
#include "../../core/diagnostics.h"
#include <QApplication>
#include <QWheelEvent>
#include <QTimer>
#include <memory>

namespace Unbound {
// Coordinates the persistent trackpad settings, contact source and native jog
// delivery. A single timer is active only while batching motion or coasting.
class TrackpadRuntime : public QObject {
public:
    TrackpadRuntime(std::shared_ptr<TrackpadPreferences> preferences,QObject *parent)
        :QObject(parent),preferences(std::move(preferences)),physics(this->preferences->value().motion),hardware(this) {
        timer.setInterval(16);timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,[this]{flush();});
        hardware.frames=[this](const auto *frames,std::size_t count){receive(frames,count);};
        this->preferences->changed=[this](auto){refresh();};
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState){refresh();});
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{cancel();hardware.stop();});
        QTimer::singleShot(0,this,[this]{refresh();});
    }
    std::function<bool()> heldEditActive;
    std::function<bool(int)> heldEditMotion;
    ~TrackpadRuntime() override {preferences->changed={};cancel();hardware.stop();}
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    TrackpadPhysics physics;
    TrackpadHardware hardware;
    TrackpadCommandRouter commands;
    QTimer timer;
    int pending=0;
    QString pendingCommand;
    bool gestureRouted=false,assignmentsActive=false,heldGesture=false,pendingHeld=false;
    int contactCount=0;
    bool claimed=false,blockedUntilLift=false;
    double lastContact=0;
    QString lastFailure;
    void releaseWheel() {if(claimed){if(qApp)qApp->removeEventFilter(this);claimed=false;}}
    void cancel(){timer.stop();pending=0;pendingCommand.clear();contactCount=0;gestureRouted=false;heldGesture=false;physics.stop();commands.end();releaseWheel();}
    bool eventFilter(QObject *,QEvent *event) override {
        // An admitted gesture owns scroll events through staggered release.
        // After full lift, only the bounded momentum tail is suppressed.
        if(!claimed || event->type()!=QEvent::Wheel || TrackpadHardware::now()-lastContact>=0.15 ||
           !MacTrackpadJogDelivery::editVisible())return false;
        return contactCount>0 || static_cast<QWheelEvent *>(event)->phase()==Qt::ScrollMomentum;
    }
    void refresh() {
        cancel();blockedUntilLift=false;
        const auto preferencesValue=preferences->value();
        auto motion=preferencesValue.motion;
        if(!preferencesValue.flickEnabled)motion.flickHalfLife=0;
        motion.threeVertical=TrackpadGestureBindings::hasVertical(preferencesValue.bindings,3);
        motion.fourVertical=TrackpadGestureBindings::hasVertical(preferencesValue.bindings,4);
        assignmentsActive=!preferencesValue.bindings.isEmpty();
        motion.threeLockAxis=preferencesValue.bindings.contains("three");
        motion.fourLockAxis=preferencesValue.bindings.contains("four");physics.configure(motion);
        if(!preferences->value().enabled || qApp->applicationState()!=Qt::ApplicationActive ||
           QCoreApplication::closingDown() || !MacNativeImageVerification::supportedImage().valid) {
            hardware.stop();return;
        }
        commands.configure(preferencesValue.bindings);
        const auto error=hardware.start();
        if(!error.isEmpty())report(error);
    }
    void receive(const TrackpadPhysics::Sample *frames,std::size_t count) {
        if(!preferences->value().enabled || qApp->applicationState()!=Qt::ApplicationActive ||
           !MacTrackpadJogDelivery::editVisible() || QApplication::activeModalWidget()){cancel();return;}
        for(std::size_t i=0;i<count;++i) {
            const auto &sample=frames[i];
            if(blockedUntilLift) {if(!sample.fingers)blockedUntilLift=false;continue;}
            if(sample.fingers && !contactCount) {
                releaseWheel();pending=0;pendingCommand.clear();gestureRouted=false;heldGesture=false;commands.end();
            } else if(sample.fingers!=contactCount && !claimed)pending=0;
            contactCount=sample.fingers;lastContact=sample.time;
            const auto delta=physics.sample(sample);
            if(delta && !gestureRouted && (contactCount==3 || contactCount==4)) {
                gestureRouted=true;if(assignmentsActive)commands.begin(contactCount);
            }
            if(delta && gestureRouted)route(delta,sample.time);
            if(delta && !claimed && gestureRouted) {claimed=true;qApp->installEventFilter(this);}
            if(!contactCount && (commands.usedCustom() || heldGesture))physics.stop();
        }
        if((pending || !pendingCommand.isEmpty() || physics.moving() || claimed) && !timer.isActive())timer.start();
    }
    void flush() {
        const auto now=TrackpadHardware::now();
        const bool heldNow=heldEditActive && heldEditActive();
        if(pendingHeld!=heldNow){pending=0;pendingCommand.clear();pendingHeld=heldNow;}
        if(claimed && now-lastContact>0.15) {
            if(contactCount){blockedUntilLift=true;cancel();return;}
            releaseWheel();
        }
        const auto coast=physics.tick(now);
        if(coast && gestureRouted && !commands.usedCustom())route(coast,now);
        if(!pendingCommand.isEmpty()) {
            const auto id=pendingCommand;pendingCommand.clear();
            const auto error=commands.execute(id);
            if(!error.isEmpty()){report(error);blockedUntilLift=contactCount!=0;cancel();return;}
        }
        if(pending) {
            const auto delta=pending;pending=0;
            const auto error=heldEditMotion && heldEditMotion(delta)?QString():MacTrackpadJogDelivery::send(delta);
            if(!error.isEmpty()){report(error);blockedUntilLift=contactCount!=0;cancel();return;}
            lastFailure.clear();
        }
        if(!physics.moving() && !claimed && pendingCommand.isEmpty())timer.stop();
    }
    void route(int delta,double now) {
        const bool heldNow=heldEditActive && heldEditActive();
        if(pendingHeld!=heldNow){pending=0;pendingCommand.clear();pendingHeld=heldNow;}
        if(heldNow){heldGesture=true;pendingCommand.clear();pending=std::clamp(pending+delta,-120,120);return;}
        if(!assignmentsActive){pending=std::clamp(pending+delta,-120,120);return;}
        const bool positive=(delta>0)!=preferences->value().motion.invert;
        QString gesture;
        switch(physics.axis()) {
            case TrackpadPhysics::Axis::Horizontal:gesture=positive?"right":"left";break;
            case TrackpadPhysics::Axis::Vertical:gesture=positive?"up":"down";break;
            case TrackpadPhysics::Axis::Circular:gesture=positive?"clockwise":"counterclockwise";break;
        }
        const auto action=commands.resolve(gesture,now);
        if(action.kind==TrackpadCommandRouter::Route::Jog) {
            if(pendingCommand.isEmpty())pending=std::clamp(pending+delta,-120,120);
        } else if(action.kind==TrackpadCommandRouter::Route::Command) {
            pending=0;pendingCommand=action.id;
        }
    }
    void report(const QString &failure) {
        if(failure==lastFailure)return;
        lastFailure=failure;
        // Failure transitions only; never log individual contact frames.
        logEvent("trackpad.native-jog-unavailable",{{"reason",failure}});
    }
};
}
