// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorverticaldrag.h"
#include "trackpadaudiooperation.h"
#include "../../core/speededitordialcommands.h"

namespace Unbound {
// Translate admitted native JOG steps into one continuous timeline drag.
// The selected clip and its starting track are discovered only on admission.
class SpeedEditorClipMotion {
public:
    QString apply(const QString &command,int steps,bool finish,ClipMoveFollow follow=ClipMoveFollow::PageJump) {
        if(finish) {
            tracks.reset();
            if(nativeActive)nativeEdit.finish();
            nativeActive=false;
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
            const auto error=nativeEdit.move(steps,operation);
            nativeActive=error.isEmpty();
            return error;
        }
        const bool vertical=command.startsWith("vertical-drag-");
        const int sign=command.endsWith("-up") || command.endsWith("-left") ||
                       (command=="speed-editor.native.move" && steps<0)?-1:1;
        if(vertical) {
            if(nativeActive){nativeEdit.finish();nativeActive=false;}
            if(drag.active() && !drag.vertical()) {
                const auto error=drag.finish();
                if(!error.isEmpty())return error;
            }
            return tracks.turn(qAbs(steps)*sign,[this](int direction){
                return begin(direction,true,ClipMoveFollow::Off);
            });
        }
        tracks.reset();
        if(drag.active() && drag.vertical()) {
            const auto error=drag.finish();
            if(!error.isEmpty())return error;
        }
        const int amount=qAbs(qBound(-120,steps,120))*sign;
        if(!drag.active() && !nativeActive) {
            const auto error=begin(amount,false,follow);
            if(!error.isEmpty() || nativeActive)return error;
        }
        if(nativeActive)return nativeEdit.move(amount,MacSpeedEditorNativeOperation::Operation::Move);
        if(!drag.moveHorizontal(amount)) {
            drag.finish(false);
            return "The timeline stopped accepting drag movement.";
        }
        return {};
    }
private:
    QString begin(int amount,bool vertical,ClipMoveFollow follow) {
        const auto views=context.activeViews();
        if(views.size()!=1)return "Focus one Edit timeline.";
        const auto clips=TimelineClipSelection::selected(views.first());
        if(clips.isEmpty() || !clips.first().timeline)return "Select a visible timeline clip.";
        if(!vertical && MacSpeedEditorNativeOperation::capability().isEmpty()) {
            nativeEdit.configureFollow(follow);
            const auto error=nativeEdit.move(amount,MacSpeedEditorNativeOperation::Operation::Move,{},clips);
            nativeActive=error.isEmpty();
            return error;
        }
        auto *surface=TimelineContentViewport::displayFor(clips.first().timeline);
        if(!surface)return "The timeline is unavailable.";
        const auto cursor=QCursor::pos();
        return drag.beginMapped(surface,cursor,clips,1,-amount,0,!vertical);
    }
    bool nativeActive=false;
    TrackpadContinuousOperation nativeEdit{nullptr};
    TrackpadResolveContext context;
    TrackpadMouseDrag drag;
    SpeedEditorVerticalDrag tracks{drag};
};
}
