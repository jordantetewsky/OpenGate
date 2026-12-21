// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadhardware.h"
#include "trackpadjogdelivery.h"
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
        this->preferences->changed=[this](auto value){physics.configure(value.motion);refresh();};
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState){refresh();});
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{cancel();hardware.stop();});
        refresh();
    }
    ~TrackpadRuntime() override {preferences->changed={};cancel();hardware.stop();}
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    TrackpadPhysics physics;
    TrackpadHardware hardware;
    QTimer timer;
    int pending=0;
    int contactCount=0;
    bool claimed=false,blockedUntilLift=false;
    double lastContact=0;
    QString lastFailure;
    void releaseWheel() {if(claimed){if(qApp)qApp->removeEventFilter(this);claimed=false;}}
    void cancel(){timer.stop();pending=0;contactCount=0;physics.stop();releaseWheel();}
    bool eventFilter(QObject *,QEvent *event) override {
        // An admitted gesture owns scroll events through staggered release.
        // After full lift, only the bounded momentum tail is suppressed.
        if(!claimed || event->type()!=QEvent::Wheel || TrackpadHardware::now()-lastContact>=0.15 ||
           !MacTrackpadJogDelivery::editVisible())return false;
        return contactCount>0 || static_cast<QWheelEvent *>(event)->phase()==Qt::ScrollMomentum;
    }
    void refresh() {
        cancel();blockedUntilLift=false;
        if(!preferences->value().enabled || qApp->applicationState()!=Qt::ApplicationActive ||
           QCoreApplication::closingDown() || !MacNativeImageVerification::supportedImage().valid) {
            hardware.stop();return;
        }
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
                releaseWheel();pending=0;
            } else if(sample.fingers!=contactCount && !claimed)pending=0;
            contactCount=sample.fingers;lastContact=sample.time;
            const auto delta=physics.sample(sample);
            pending=std::clamp(pending+delta,-120,120);
            if(delta && !claimed && (contactCount==3 || contactCount==4)) {
                claimed=true;qApp->installEventFilter(this);
            }
        }
        if((pending || physics.moving() || claimed) && !timer.isActive())timer.start();
    }
    void flush() {
        const auto now=TrackpadHardware::now();
        if(claimed && now-lastContact>0.15) {
            if(contactCount){blockedUntilLift=true;cancel();return;}
            releaseWheel();
        }
        pending=std::clamp(pending+physics.tick(now),-120,120);
        if(pending) {
            const auto error=MacTrackpadJogDelivery::send(pending);pending=0;
            if(!error.isEmpty()){report(error);blockedUntilLift=contactCount!=0;cancel();return;}
            lastFailure.clear();
        }
        if(!physics.moving() && !claimed)timer.stop();
    }
    void report(const QString &failure) {
        if(failure==lastFailure)return;
        lastFailure=failure;
        // Failure transitions only; never log individual contact frames.
        logEvent("trackpad.native-jog-unavailable",{{"reason",failure}});
    }
};
}
