// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmousedrag.h"

namespace Unbound {
// Translate admitted native JOG steps into one continuous timeline drag.
// The selected clip and its starting track are discovered only on admission.
class SpeedEditorClipMotion {
public:
    QString apply(const QString &command,int steps,bool finish) {
        if(finish) {
            drag.finish();
            return {};
        }
        if(!steps)return {};
        if(!qApp || qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget() ||
           QApplication::activePopupWidget() || context.page()!="edit") {
            drag.finish(false);
            return "Open the Edit timeline to jog selected clips.";
        }
        const bool vertical=command.startsWith("vertical-drag-");
        const int sign=command.endsWith("-up") || command.endsWith("-left") ||
                       (command=="speed-editor.native.move" && steps<0)?-1:1;
        if(!drag.active()) {
            QVector<TimelineClipSelection::Clip> clips;
            context.selection(&clips);
            if(clips.isEmpty() || !clips.first().timeline)return "Select a visible timeline clip.";
            auto *surface=TimelineContentViewport::displayFor(clips.first().timeline);
            if(!surface)return "The timeline is unavailable.";
            const auto cursor=QCursor::pos();
            const auto error=drag.beginMapped(surface,cursor,clips,-sign,1,0,!vertical);
            if(!error.isEmpty())return error;
            if(vertical && qAbs(steps)==1)return {};
            if(vertical)steps-=steps>0?1:-1;
        }
        const auto amount=qAbs(qBound(-120,steps,120))*sign;
        const auto movement=vertical?QPointF(0,amount*qMax(1,drag.rowHeight())):QPointF(amount,0);
        if(!drag.moveBy(movement)) {
            drag.finish(false);
            return "The timeline stopped accepting drag movement.";
        }
        return {};
    }
private:
    TrackpadResolveContext context;
    TrackpadMouseDrag drag;
};
}
