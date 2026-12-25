// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/paneldivider.h"
#include "../../../src/core/timelinecontentviewport.h"
#include "../../../src/core/latencystats.h"
#include <QThread>

namespace OpenGateTest {
// Compare the same populated timeline with native opaque resize and a managed
// divider. Include Qt event delivery and a forced capture in every sample.
inline bool measureTimelineDivider(Unbound::TimelineContentViewport &viewport,bool managed) {
    QWidget *parent=viewport.parentWidget();
    QSplitter native(Qt::Horizontal,parent);
    Unbound::PanelSplitter optimized(Qt::Horizontal,parent);
    QSplitter &split=managed?static_cast<QSplitter &>(optimized):native;
    split.setGeometry(0,0,1800,820);
    split.setOpaqueResize(true);
    split.addWidget(&viewport);
    split.addWidget(new QWidget);
    split.setSizes({1400,400});
    split.show();
    TimelineViewportFixture::settle();
    auto *handle=split.handle(1);
    const QPoint start=handle->mapToGlobal(handle->rect().center());
    const int initial=viewport.width();
    const auto send=[&](QEvent::Type type,int offset) {
        const auto at=start+QPoint(offset,0);
        QMouseEvent event(type,handle->mapFromGlobal(at),at,type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                          type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(handle,&event);
    };
    Unbound::LatencyStats motion,dispatch,delivery,readback;
    int changes=0,prior=viewport.nativeView()->width();
    send(QEvent::MouseButtonPress,0);
    for(int i=1;i<=40;++i) {
        QElapsedTimer timer;
        timer.start();
        send(QEvent::MouseMove,i*2);
        const auto sent=timer.nsecsElapsed();
        for(int event=0;event<3;++event)QApplication::processEvents();
        const auto delivered=timer.nsecsElapsed();
        viewport.presentation()->grab();
        const auto captured=timer.nsecsElapsed();
        dispatch.add(sent);
        delivery.add(delivered);
        readback.add(captured-delivered);
        motion.add(captured);
        if(prior!=viewport.nativeView()->width())++changes;
        prior=viewport.nativeView()->width();
        if(timer.elapsed()<9)QThread::msleep(9-timer.elapsed());
    }
    QElapsedTimer finish;
    finish.start();
    send(QEvent::MouseButtonRelease,80);
    TimelineViewportFixture::settle();
    const auto settledMs=finish.nsecsElapsed()/1e6;
    const auto final=viewport.presentation()->grab().toImage();
    const auto finishMs=finish.nsecsElapsed()/1e6;
    const bool correct=qAbs(viewport.width()-initial-80)<=1 &&
                       viewport.presentation()->size()==viewport.size() &&
                       qAbs(viewport.nativeView()->viewport()->width()-viewport.width()-260+viewport.headerWidth())<=4;
    std::printf("%s divider motion median %.3f p95 %.3f ms, %d native changes, release %.3f ms\n",
                managed?"managed":"native",motion.summary()["p50_ms"].toDouble(),
                motion.summary()["p95_ms"].toDouble(),changes,finishMs);
    std::printf("  p95 dispatch %.3f ms, through event delivery %.3f ms, forced grab %.3f ms, release before grab %.3f ms\n",
                dispatch.summary()["p95_ms"].toDouble(),delivery.summary()["p95_ms"].toDouble(),
                readback.summary()["p95_ms"].toDouble(),settledMs);
    viewport.setParent(parent);
    return correct && !final.isNull() && (!managed || changes<40);
}
}
