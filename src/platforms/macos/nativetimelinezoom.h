// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativetimelineclippaint.h"
#include <QApplication>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace Unbound {
// Deliver precise Option-wheel input to the real or scaled timeline surface.
class NativeTimelineZoom {
public:
    // Each gesture retains its own subpixel remainder. Dial steps use
    // the same log-scale units as pinch.
    class Motion {
    public:
        void reset() {fraction=0;}
        void pinch(QWidget &surface,QPointF anchor,double magnification) {
            apply(surface,anchor,std::clamp(std::log1p(magnification)*300.,-120.,120.));
        }
        void dial(QWidget &surface,QPointF anchor,int steps) {
            const auto amount=std::clamp(steps,-256,256)*(300./96.);
            if(fraction*amount<0)reset();
            apply(surface,anchor,amount);
        }
    private:
        double fraction=0;
        void apply(QWidget &surface,QPointF anchor,double amount) {
            fraction+=amount;
            const int pixels=int(fraction);
            fraction-=pixels;
            NativeTimelineZoom::deliver(surface,anchor,pixels);
        }
    };
    static void deliver(QWidget &surface,QPointF global,int pixels) {
        if(!pixels)return;
        const QPointF local=global-surface.mapToGlobal(QPoint());
        QWheelEvent wheel(local,global,QPoint(0,pixels),QPoint(0,pixels*2),Qt::NoButton,
            Qt::AltModifier,Qt::NoScrollPhase,false,Qt::MouseEventSynthesizedBySystem);
        QApplication::sendEvent(&surface,&wheel);
        if(auto *view=qobject_cast<QGraphicsView *>(surface.parentWidget()))
            NativeTimelineClipPaint::motionDelivered(view);
    }
};
}
