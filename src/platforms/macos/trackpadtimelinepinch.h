// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadresolvecontext.h"
#include <QGraphicsView>
#include <QNativeGestureEvent>
#include <QTouchDevice>
#include <QWheelEvent>
#include <cmath>
#include <algorithm>

namespace Unbound {
// Convert macOS trackpad magnification to Resolve's native Option-wheel input.
// The visible timeline surface remains responsible for zoom and coordinates.
class TrackpadTimelinePinch {
public:
    void reset() { target=nullptr;fraction=0; }
    bool handle(QWidget *receiver,QWidget *focus,QNativeGestureEvent &gesture,bool multiContactOwned) {
        // Qt first delivers native gestures to QWindow and then forwards them
        // to the widget under the pointer. Only the widget delivery owns state.
        if(!receiver)return false;
        if(gesture.gestureType()==Qt::BeginNativeGesture || gesture.gestureType()==Qt::EndNativeGesture) {
            reset();return false;
        }
        if(gesture.gestureType()!=Qt::ZoomNativeGesture || !gesture.device() ||
           gesture.device()->type()!=QTouchDevice::TouchPad)return false;
        auto *surface=timelineSurface(receiver);
        const bool returningToEdit = focus && focus->objectName()=="buttonConformPanel";
        if(!surface || !surface->isVisible() ||
           (!returningToEdit && TrackpadResolveContext::panelFor(focus)!="timeline")) {
            reset();return false;
        }
        if(multiContactOwned){reset();return true;}
        if(gesture.modifiers() & (Qt::ShiftModifier|Qt::ControlModifier|Qt::MetaModifier))return false;
        const auto magnification=gesture.value();
        if(!std::isfinite(magnification) || magnification<=-1)return false;
        if(target!=surface){reset();target=surface;}
        // Cocoa reports incremental scale changes. Logarithmic accumulation
        // preserves equal zoom in/out distances and retains subpixel movement.
        fraction+=std::clamp(std::log1p(magnification)*300.,-120.,120.);
        const int pixels=static_cast<int>(fraction);fraction-=pixels;
        if(pixels) {
            const QPointF global=gesture.screenPos();
            const QPointF local=global-surface->mapToGlobal(QPoint());
            // Matches Qt Cocoa precise-scroll conversion (two angle units per
            // pixel). The same viewport or scaled-view router handles Option-wheel.
            QWheelEvent wheel(local,global,QPoint(0,pixels),QPoint(0,pixels*2),Qt::NoButton,
                Qt::AltModifier,Qt::NoScrollPhase,false,Qt::MouseEventSynthesizedBySystem);
            QApplication::sendEvent(surface,&wheel);
            if (auto *view = qobject_cast<QGraphicsView *>(surface->parentWidget()))
                NativeTimelineClipPaint::motionDelivered(view);
        }
        gesture.accept();return true;
    }
private:
    QPointer<QWidget> target;
    double fraction=0;
    static QWidget *timelineSurface(QWidget *widget) {
        for(auto *ancestor=widget;ancestor;ancestor=ancestor->parentWidget()) {
            if(ancestor->objectName()=="openGateTimelineContentLayer")return ancestor;
            if(ancestor->objectName()=="m_TiTimelineView") {
                if(auto *view=qobject_cast<QGraphicsView *>(ancestor))return view->viewport();
                return nullptr;
            }
        }
        return nullptr;
    }
};
}
