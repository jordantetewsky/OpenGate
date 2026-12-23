// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/diagnostics.h"
#include "../../core/timelineclipfollow.h"
#include "../../core/nativefixedplayhead.h"
#include <QApplication>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QPointer>
#include <QScopedValueRollback>
#include <QWheelEvent>

namespace Unbound {
// Delivers native horizontal scrolling for one admitted clip movement. The
// root view routes the wheel to its native track section and linked ruler.
class TrackpadMoveViewport {
public:
    bool deliveringWheel()const{return delivering;}
    void begin(ClipMoveFollow mode){
        auto *action=nativeFixedPlayheadAction();
        if(!action || !action->isCheckable()){logEvent("trackpad.move.fixed-playhead-unavailable",{{"mode",int(mode)}});return;}
        originalFixed=action->isChecked();fixedCaptured=true;
        const bool wanted=mode==ClipMoveFollow::Smooth;
        if(originalFixed!=wanted)action->trigger();
        logEvent("trackpad.move.fixed-playhead",{{"original",originalFixed},{"requested",wanted},{"mode",int(mode)}});
    }
    void reset(){
        if(fixedCaptured){
            if(auto *action=nativeFixedPlayheadAction();action && action->isCheckable() && action->isChecked()!=originalFixed)action->trigger();
            fixedCaptured=false;
        }
        if(attempts)logEvent("trackpad.move.viewport-summary",{{"attempts",attempts},{"accepted",accepted},
            {"observed_motion",observedMotion},{"requested_pixels",requestedPixels}});
        lastView=nullptr;lastBounds={};lastShift=0;pageLatched=0;attempts=accepted=observedMotion=requestedPixels=0;delivering=false;
    }
    void reveal(QGraphicsView *surface,QGraphicsView *timeline,const QRect &bounds,int direction,ClipMoveFollow mode=ClipMoveFollow::Smooth) {
        if(mode==ClipMoveFollow::Smooth && fixedCaptured)return;
        if(!surface || !surface->viewport() || !surface->isVisible())return;
        const int width=surface->viewport()->width();
        const int shift=timelineClipFollowOffset(bounds.left(),bounds.right(),width,direction,mode);
        if(!shift){lastShift=0;pageLatched=0;return;}
        if(mode==ClipMoveFollow::PageJump && pageLatched==direction)return;
        if(mode==ClipMoveFollow::PageJump)pageLatched=direction;
        // A clamped or unavailable native scroll must not repeat indefinitely
        // while fingers are stationary. Actual movement changes the bounds.
        if(lastView==surface && lastBounds==bounds && lastShift==shift)return;
        lastView=surface;lastBounds=bounds;lastShift=shift;
        QWidget *target=surface->viewport();QPoint local=target->rect().center();
        if(timeline && timeline!=surface && timeline->isVisible()) {
            auto *proxy=surface->graphicsProxyWidget();
            if(proxy && proxy->scene()==timeline->scene()) {
                local=timeline->mapFromScene(proxy->mapToScene(surface->viewport()->mapTo(surface,local)));
                if(timeline->viewport()->rect().contains(local))target=timeline->viewport();
                else local=target->rect().center();
            }
        }
        const int pixels=-std::clamp(shift,-std::max(1,width),std::max(1,width));
        QWheelEvent event(local,target->mapToGlobal(local),QPoint(pixels,0),QPoint(pixels,0),
            Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false,Qt::MouseEventSynthesizedBySystem);
        event.setAccepted(false);
        const auto name=surface->objectName();
        const auto anchor=surface->mapToScene(QPoint());const QPointer<QGraphicsView> alive=surface;
        QScopedValueRollback<bool> guard(delivering,true);
        QApplication::sendEvent(target,&event);
        const int observed=alive?-alive->mapFromScene(anchor).x():0;
        requestedPixels+=std::abs(pixels);accepted+=event.isAccepted();observedMotion+=std::abs(observed);
        if(++attempts==1 || attempts%64==0)logEvent("trackpad.move.viewport-follow",{{"requested_pixels",shift},
            {"native_wheel_accepted",event.isAccepted()},{"observed_pixels",observed},{"surface",name},{"attempt",attempts}});
    }
private:
    bool fixedCaptured=false,originalFixed=false;
    QPointer<QGraphicsView> lastView;
    QRect lastBounds;int lastShift=0,pageLatched=0,attempts=0,accepted=0,observedMotion=0,requestedPixels=0;bool delivering=false;
};
}
