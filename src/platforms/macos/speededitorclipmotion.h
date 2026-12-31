// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmousedrag.h"
#include "trackpadaudiooperation.h"
#include "../../core/gesturespeed.h"
#include "../../core/speededitordialcommands.h"
#include "../../core/trackpadphysics.h"

namespace Unbound {
// Translate admitted native JOG steps into one continuous timeline drag.
// The selected clip and its starting track are discovered only on admission.
class SpeedEditorClipMotion {
public:
    QString apply(const QString &command,int steps,bool finish,double sensitivity=TrackpadPhysics::Settings{}.linearSensitivity) {
        if(finish) {
            if(nativeActive)nativeEdit.finish();
            nativeActive=false;
            speed.reset();
            return drag.finish();
        }
        if(!steps)return {};
        if(!qApp || qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget() ||
           QApplication::activePopupWidget() || context.page()!="edit") {
            apply({},0,true);
            return "Open the Edit timeline to jog selected clips.";
        }
        if(SpeedEditorDialCommands::edit(command) && command!=SpeedEditorDialCommands::move) {
            const auto operation=MacSpeedEditorNativeOperation::operation(command);
            const auto delta=speed.scale(GestureSpeed::Action::Jog,steps);
            if(!delta)return {};
            const auto error=nativeEdit.move(delta,operation);
            nativeActive=error.isEmpty();
            return error;
        }
        const bool vertical=command.startsWith("vertical-drag-");
        const int sign=command.endsWith("-up") || command.endsWith("-left") ||
                       (command=="speed-editor.native.move" && steps<0)?-1:1;
        if(vertical && nativeActive) {
            nativeEdit.finish();
            nativeActive=false;
        } else if(!vertical && drag.active() && drag.vertical()) {
            const auto error=drag.finish();
            if(!error.isEmpty())return error;
        }
        steps=speed.scale(GestureSpeed::Action::Drag,steps);
        if(!steps)return {};
        if(!drag.active() && !nativeActive) {
            const auto views=context.activeViews();
            if(views.size()!=1)return "Focus one Edit timeline.";
            const auto clips=TimelineClipSelection::selected(views.first());
            if(clips.isEmpty() || !clips.first().timeline)return "Select a visible timeline clip.";
            if(!vertical && MacSpeedEditorNativeOperation::capability().isEmpty()) {
                const auto error=nativeEdit.move(qAbs(steps)*sign,MacSpeedEditorNativeOperation::Operation::Move,{},clips);
                nativeActive=error.isEmpty();
                return error;
            }
            auto *surface=TimelineContentViewport::displayFor(clips.first().timeline);
            if(!surface)return "The timeline is unavailable.";
            const auto cursor=QCursor::pos();
            const auto error=drag.beginMapped(surface,cursor,clips,1,-sign,0,!vertical);
            if(!error.isEmpty())return error;
            if(vertical && qAbs(steps)==1)return {};
            if(vertical)steps-=steps>0?1:-1;
        }
        if(nativeActive) {
            return nativeEdit.move(qAbs(steps)*sign,MacSpeedEditorNativeOperation::Operation::Move);
        }
        const auto amount=qAbs(qBound(-120,steps,120))*sign;
        if(!drag.moveDial(amount,sensitivity)) {
            drag.finish(false);
            return "The timeline stopped accepting drag movement.";
        }
        return {};
    }
private:
    bool nativeActive=false;
    GestureSpeed::Motion speed;
    TrackpadContinuousOperation nativeEdit{nullptr};
    TrackpadResolveContext context;
    TrackpadMouseDrag drag;
};
}
