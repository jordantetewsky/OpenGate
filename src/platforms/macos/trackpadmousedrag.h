// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadresolvecontext.h"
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
    QString begin() {
        if(down)return {};
        if(qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget() || QApplication::activePopupWidget())return "Resolve is not ready to drag.";
        if(!CGPreflightPostEventAccess())return "Mouse Drag needs macOS Accessibility permission for Resolve.";
        if(CGEventSourceButtonState(kCGEventSourceStateCombinedSessionState,kCGMouseButtonLeft))return "Release the physical mouse button first.";
        auto *widget=QApplication::widgetAt(QCursor::pos());
        if(TrackpadResolveContext::panelFor(widget)!="timeline")return "Point at the Edit timeline to drag.";
        for(auto *ancestor=widget;ancestor;ancestor=ancestor->parentWidget())if(ancestor->objectName()=="m_TiTimelineView" || ancestor->objectName()=="frameTimelineTracksContainer") {
            surface=ancestor;break;
        }
        if(!surface)return "The native timeline drag surface is unavailable.";
        const auto event=CGEventCreate(nullptr);if(!event)return "The mouse location is unavailable.";
        const auto point=CGEventGetLocation(event);CFRelease(event);position=QPointF(point.x,point.y);last=position;
        down=post(kCGEventLeftMouseDown);return down?QString():QString("Could not begin Mouse Drag.");
    }
    void sample(double dx,double dy,int circularDelta,bool circular,double linearSensitivity) {
        if(!down || !surface)return;
        const auto bounds=QRect(surface->mapToGlobal(QPoint()),surface->size());
        if(bounds.width()<3 || bounds.height()<3)return;
        const auto screen=surface->window()->screen();const auto size=screen?screen->geometry().size():bounds.size();
        const double x=circular?circularDelta*size.width()/std::max(20.,linearSensitivity):dx*size.width();
        const double y=circular?0:-dy*size.height();
        position.setX(std::clamp(position.x()+x,double(bounds.left()+1),double(bounds.right()-1)));
        position.setY(std::clamp(position.y()+y,double(bounds.top()+1),double(bounds.bottom()-1)));
    }
    void flush() {
        if(!down)return;
        if(!surface || qApp->applicationState()!=Qt::ApplicationActive){finish(false);return;}
        if(position==last)return;
        CGWarpMouseCursorPosition(CGPointMake(position.x(),position.y()));
        post(kCGEventLeftMouseDragged);last=position;
    }
    void finish(bool deliver=true) {
        if(!down)return;
        if(deliver && surface && qApp->applicationState()==Qt::ApplicationActive && position!=last){CGWarpMouseCursorPosition(CGPointMake(position.x(),position.y()));post(kCGEventLeftMouseDragged);}
        if(!deliver)position=last;
        post(kCGEventLeftMouseUp);down=false;surface=nullptr;
    }
    ~TrackpadMouseDrag(){finish(false);}
private:
    QPointer<QWidget> surface;QPointF position,last;bool down=false;
    bool post(CGEventType type) {
        auto event=CGEventCreateMouseEvent(nullptr,type,CGPointMake(position.x(),position.y()),kCGMouseButtonLeft);
        if(!event)return false;
        CGEventSetFlags(event,0);CGEventPostToPid(getpid(),event);CFRelease(event);return true;
    }
};
}
