// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativetimelineclippaint.h"
#include <QApplication>
#include <QWheelEvent>

namespace Unbound {
// Deliver precise Option-wheel input to the real or scaled timeline surface.
class NativeTimelineZoom {
public:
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
