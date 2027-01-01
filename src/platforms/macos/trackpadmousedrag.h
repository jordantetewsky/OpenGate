// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadresolvecontext.h"
#include "trackpadclipdragtarget.h"
#include "trackpadverticalfollow.h"
#include "../../core/trackpaddragmotion.h"
#include <CoreGraphics/CoreGraphics.h>
#include <QApplication>
#include <QMouseEvent>
#include <QScreen>
#include <unistd.h>

namespace Unbound {
// Own one drag through lift or cancellation. Explicit track commands use
// the timeline's Qt input path. Free drags use the native mouse cursor.
class TrackpadMouseDrag {
public:
    bool active() const{return down;}
    using Mode=TrackpadDragMotion::Mode;
    bool horizontalClip() const {return down && motion.horizontalClip();}
    bool vertical() const {return motion.isVertical();}
    bool usesVerticalInput() const {return motion.usesVerticalInput();}
    bool handleKey(QKeyEvent &event) {
        const bool wasVertical=vertical();
        if(!motion.handleKey(event))return false;
        if(mapped && wasVertical!=vertical()) {
            position=last;
            firstTrack=0;
            firstSample=false;
        }
        return true;
    }
    void deactivate() {motion.deactivate();}
    bool moveTrack(int direction) {
        if(!mapped || !down || !surface || !surface->isVisible() || !vertical())return false;
        const auto next=TrackpadClipDragTarget::nextTrack(surface,last.toPoint(),direction);
        if(next.isNull())return false;
        position=next;
        firstTrack=0;
        firstSample=false;
        move();
        return down && surface && position==last;
    }
    bool moveHorizontal(int amount) {
        if(!mapped || !down || !surface || !surface->isVisible())return false;
        const auto bounds=QRect(surface->mapToGlobal(QPoint()),surface->size()).adjusted(1,1,-1,-1);
        if(bounds.isEmpty())return false;
        position=last+QPointF(amount,0);
        position.setX(std::clamp(position.x(),double(bounds.left()),double(bounds.right())));
        if(!vertical())position.setY(std::clamp(position.y(),double(bounds.top()),double(bounds.bottom())));
        firstTrack=0;
        firstSample=false;
        move();
        return down && surface && position==last;
    }
    // A mapped swipe or turn must cross a track boundary on admission,
    // even if the next contact frame is already a lift.
    QString beginMapped(QWidget *widget,QPoint cursor,const QVector<TimelineClipSelection::Clip> &selected,
                        int conversion,int delta,int key=0,bool horizontal=false) {
        if(down || !conversion || !delta)return "Cannot start a clip drag.";
        const int direction=delta>0?-conversion:conversion;
        const auto start=TrackpadClipDragTarget::selectedStart(widget,cursor,selected,horizontal?0:direction);
        if(!start.surface)return selected.isEmpty()?"Select a clip to drag.":"No visible drag point on the selected clip.";
        if(!horizontal && start.destination.isNull())return "No adjacent visible track in that direction.";
        surface=start.surface;
        mapped=true;
        rejected=false;
        firstSample=!horizontal;
        origin=last=position=start.global;
        firstTrack=horizontal?0:double(start.destination.y()-start.global.y());
        follow.begin(start);
        motion.begin(key?Mode::Switchable:horizontal?Mode::Horizontal:Mode::Vertical,key,conversion,!horizontal);
        down=true;
        if(!send(QEvent::MouseButtonPress,position) || !down || !surface) {
            finish(false);
            return "The timeline did not accept the drag press.";
        }
        if(!start.track || !start.track->scene() || !start.clip) {
            finish(false);
            return "The selected clip changed during the drag press.";
        }
        const auto grabber=start.track->scene()->mouseGrabberItem();
        if(grabber && TimelineClipSelection::container(grabber)!=start.clip) {
            finish(false);
            return "Another timeline control captured the drag press.";
        }
        if(horizontal)return {};
        last=start.destination;
        follow.apply(last);
        if((!send(QEvent::MouseMove,last) && !follow.ownsGrab()) || !down || !surface) {
            finish(false);
            return "The timeline did not accept the drag movement.";
        }
        return {};
    }
    QString begin(Mode mode, int key, const QVector<TimelineClipSelection::Clip> &selected,int horizontalToVertical=0,
                  int delta=0) {
        if(down)return {};
        if(qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget() || QApplication::activePopupWidget())return "Resolve is not ready to drag.";
        if(CGEventSourceButtonState(kCGEventSourceStateCombinedSessionState,kCGMouseButtonLeft))return "Release the physical mouse button first.";
        const auto cursor=QCursor::pos();
        auto *widget=QApplication::widgetAt(cursor);
        if(TrackpadResolveContext::panelFor(widget)!="timeline")return "Point at the Edit timeline to drag.";
        if((mode==Mode::Vertical || mode==Mode::Switchable) && horizontalToVertical)
            return beginMapped(widget,cursor,selected,horizontalToVertical,delta,key,mode==Mode::Switchable);
        if(!CGPreflightPostEventAccess())return "Mouse Drag needs macOS Accessibility permission for Resolve.";
        surface=TrackpadClipDragTarget::surface(widget,cursor,mode!=Mode::Free,mode==Mode::Horizontal ? &selected : nullptr);
        if(!surface)return mode==Mode::Horizontal ? "Point at a selected clip to move it." : "Point at the timeline to drag.";
        const auto event=CGEventCreate(nullptr);
        if(!event)return "The mouse location is unavailable.";
        const auto point=CGEventGetLocation(event);
        CFRelease(event);
        position=QPointF(point.x,point.y);
        last=position;
        down=post(kCGEventLeftMouseDown);
        if(down)motion.begin(mode,key,horizontalToVertical);
        return down?QString():QString("Could not begin Mouse Drag.");
    }
    QPointF sample(double dx,double dy,int circularDelta,bool circular,double linearSensitivity,double speed=1.) {
        if(!down || !surface)return {};
        const auto bounds=QRect(surface->mapToGlobal(QPoint()),surface->size());
        if(bounds.width()<3 || bounds.height()<3)return {};
        auto offset=motion.displacement({dx,dy},circular,circularDelta,linearSensitivity,screenSize(bounds));
        if(horizontalClip())offset.rx()*=speed;
        if(mapped && firstSample) {
            firstSample=false;
            return last-origin;
        }
        position.setX(std::clamp(position.x()+offset.x(),double(bounds.left()+1),double(bounds.right()-1)));
        position.ry()+=offset.y();
        if(!mapped || !vertical())
            position.setY(std::clamp(position.y(),double(bounds.top()+1),double(bounds.bottom()-1)));
        return offset;
    }
    QString flush(bool foreground) {
        if(!down)return {};
        if(!surface || !surface->isVisible() || !foreground){finish(false);return "Timeline drag interrupted.";}
        move();
        if(mapped && rejected){finish(false);return "Timeline rejected the drag movement.";}
        return {};
    }
    QString finish(bool deliver=true) {
        if(!down)return {};
        if(deliver && surface && surface->isVisible())move();
        down=false;
        if(mapped)send(QEvent::MouseButtonRelease,last);
        else {position=last;post(kCGEventLeftMouseUp);}
        surface=nullptr;
        follow={};
        mapped=false;
        motion.finish();
        return rejected?QString("Timeline rejected the drag movement."):QString{};
    }
    ~TrackpadMouseDrag(){finish(false);}
private:
    TrackpadDragMotion motion;
    TrackpadVerticalFollow follow;
    bool mapped=false,firstSample=true,rejected=false;
    QPointF origin;
    double firstTrack=0;
    QPointer<QWidget> surface;QPointF position,last;bool down=false;
    QSize screenSize(const QRect &bounds) const {
        const auto *screen=surface->window()->screen();
        return screen?screen->geometry().size():bounds.size();
    }
    void move() {
        if(mapped) {
            // Hold the first landing until the finger catches up. After
            // that, a reversal may return to the starting track.
            const auto travel=position.y()-origin.y();
            if(firstTrack && travel*firstTrack>=0 && qAbs(travel)<qAbs(firstTrack))return;
            firstTrack=0;
            const bool scrolled=vertical() && position.y()!=last.y() && follow.apply(position);
            if(position!=last || scrolled) {
                rejected=!send(QEvent::MouseMove,position) && !follow.ownsGrab();
                if(!rejected)last=position;
            }
            return;
        }
        if(position==last)return;
        CGWarpMouseCursorPosition(CGPointMake(position.x(),position.y()));
        if(post(kCGEventLeftMouseDragged))last=position;
    }
    bool send(QEvent::Type type,QPointF global) {
        if(!surface)return false;
        const auto local=surface->mapFromGlobal(global.toPoint());
        QMouseEvent event(type,local,surface->mapTo(surface->window(),local),global,
                          type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                          type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(surface,&event);
        return event.isAccepted();
    }
    bool post(CGEventType type) {
        auto event=CGEventCreateMouseEvent(nullptr,type,CGPointMake(position.x(),position.y()),kCGMouseButtonLeft);
        if(!event)return false;
        CGEventSetFlags(event,0);CGEventPostToPid(getpid(),event);CFRelease(event);return true;
    }
};
}
