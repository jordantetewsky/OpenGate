// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadresolvecontext.h"
#include "trackpadclipdragtarget.h"
#include "../../core/trackpaddragmotion.h"
#include <CoreGraphics/CoreGraphics.h>
#include <QApplication>
#include <QScreen>
#include <unistd.h>

namespace Unbound {
// A single native mouse drag anchored under the pointer. Events are posted to
// Resolve's own process and the button is released on lift or cancellation.
// Geometry is accumulated on contact frames and delivered by the jog batch timer.
class TrackpadMouseDrag {
public:
    bool active() const{return down;}
    using Mode=TrackpadDragMotion::Mode;
    bool vertical() const {return motion.isVertical();}
    bool usesVerticalInput() const {return motion.usesVerticalInput();}
    bool handleKey(QKeyEvent &event) {return motion.handleKey(event);}
    void deactivate() {motion.deactivate();}
    QString begin(Mode mode, int key, const QVector<TimelineClipSelection::Clip> &selected,int horizontalToVertical=0) {
        if(down)return {};
        if(qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget() || QApplication::activePopupWidget())return "Resolve is not ready to drag.";
        if(!CGPreflightPostEventAccess())return "Mouse Drag needs macOS Accessibility permission for Resolve.";
        if(CGEventSourceButtonState(kCGEventSourceStateCombinedSessionState,kCGMouseButtonLeft))return "Release the physical mouse button first.";
        const auto cursor=QCursor::pos();
        auto *widget=QApplication::widgetAt(cursor);
        if(TrackpadResolveContext::panelFor(widget)!="timeline")return "Point at the Edit timeline to drag.";
        if(mode==Mode::Vertical && horizontalToVertical) {
            const auto start=TrackpadClipDragTarget::selectedStart(widget,cursor,selected);
            if(!start.surface)return "Select a visible timeline clip for vertical drag.";
            surface=start.surface;
            position=start.global;
        } else {
            surface=TrackpadClipDragTarget::surface(widget,cursor,mode!=Mode::Free,mode==Mode::Horizontal ? &selected : nullptr);
            if(!surface)return mode==Mode::Horizontal ? "Point at a selected clip to move it." : "Point at the timeline to drag.";
            const auto event=CGEventCreate(nullptr);
            if(!event)return "The mouse location is unavailable.";
            const auto point=CGEventGetLocation(event);
            CFRelease(event);
            position=QPointF(point.x,point.y);
        }
        last=position;
        down=post(kCGEventLeftMouseDown);
        if(down)motion.begin(mode,key,horizontalToVertical);
        return down?QString():QString("Could not begin Mouse Drag.");
    }
    QPointF sample(double dx,double dy,int circularDelta,bool circular,double linearSensitivity) {
        if(!down || !surface)return {};
        const auto bounds=QRect(surface->mapToGlobal(QPoint()),surface->size());
        if(bounds.width()<3 || bounds.height()<3)return {};
        const auto screen=surface->window()->screen();const auto size=screen?screen->geometry().size():bounds.size();
        const auto offset=motion.displacement({dx,dy},circular,circularDelta,linearSensitivity,size);
        position.setX(std::clamp(position.x()+offset.x(),double(bounds.left()+1),double(bounds.right()-1)));
        position.setY(std::clamp(position.y()+offset.y(),double(bounds.top()+1),double(bounds.bottom()-1)));
        return offset;
    }
    void flush() {
        if(!down)return;
        if(!surface || !surface->isVisible() || qApp->applicationState()!=Qt::ApplicationActive){finish(false);return;}
        if(position==last)return;
        CGWarpMouseCursorPosition(CGPointMake(position.x(),position.y()));
        post(kCGEventLeftMouseDragged);last=position;
    }
    void finish(bool deliver=true) {
        if(!down)return;
        if(deliver && surface && surface->isVisible() && qApp->applicationState()==Qt::ApplicationActive && position!=last) {
            CGWarpMouseCursorPosition(CGPointMake(position.x(),position.y()));
            post(kCGEventLeftMouseDragged);
        } else position=last;
        post(kCGEventLeftMouseUp);down=false;surface=nullptr;motion.finish();
    }
    ~TrackpadMouseDrag(){finish(false);}
private:
    TrackpadDragMotion motion;
    QPointer<QWidget> surface;QPointF position,last;bool down=false;
    bool post(CGEventType type) {
        auto event=CGEventCreateMouseEvent(nullptr,type,CGPointMake(position.x(),position.y()),kCGMouseButtonLeft);
        if(!event)return false;
        CGEventSetFlags(event,0);CGEventPostToPid(getpid(),event);CFRelease(event);return true;
    }
};
}
