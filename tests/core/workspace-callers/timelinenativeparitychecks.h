// SPDX-License-Identifier: MIT
#pragma once
#include "timelineviewportfixtures.h"
#include "../../../src/core/nativetimelineclippaint.h"
#include "../../../src/core/timelinecontentviewport.h"

namespace OpenGateTest {
// Keep one real Qt scene for all three presentations. Capture the reference
// before attaching any OpenGate paint or viewport helpers.
template<class Check> void timelineNativeParityChecks(Check check) {
    TimelineViewportFixture fixture;
    auto *view=fixture.view;
    auto *tracks=qobject_cast<QGraphicsView *>(view->tracksProxy->widget());
    auto *clip=new UiTiClipContainer;
    clip->setZValue(20);
    view->tracksScene->addItem(clip);
    auto *cursor=view->sequence->addRect(0,0,3,400,Qt::NoPen,QBrush(Qt::red));
    cursor->setZValue(1000);
    auto capture=[&](QWidget *surface,int x) {
        cursor->setX(x);
        TimelineViewportFixture::settle();
        return surface->grab().toImage();
    };
    const auto reference=capture(view->viewport(),350);
    const auto moved=capture(view->viewport(),410);
    const auto pixel=[](const QImage &image,int x,int y) {
        return image.pixelColor((QPointF(x,y)*image.devicePixelRatioF()).toPoint());
    };
    check(pixel(reference,351,70)==Qt::red && pixel(moved,411,70)==Qt::red &&
          pixel(moved,351,70)==clip->fill,"unmodified native scene draws and clears the playhead");
    auto *bindings=Unbound::TimelineClipColorBindings::ensure(view);
    auto *overlay=new Unbound::NativeTimelineClipPaint(view);
    check(capture(view->viewport(),350)==reference && capture(view->viewport(),410)==moved,
          "Original Edit with no assignments matches the native reference pixel for pixel");
    const QColor tint(96,185,70);
    check(bindings->apply(tracks,clip,tint),"assign color on the original scene");
    const auto painted=capture(view->viewport(),350);
    const auto next=capture(view->viewport(),410);
    check(overlay->isVisible() && pixel(painted,351,70)==Qt::red &&
          pixel(next,411,70)==Qt::red && pixel(next,351,70)==tint &&
          pixel(next,411,25)==pixel(moved,411,25),
          "Original Edit keeps the red line above color and restores its old pixels");
    Unbound::TimelineContentViewport managed(view,&fixture.timeline);
    fixture.layout->addWidget(&managed);
    managed.show();
    managed.configure(1.,260,0,true);
    TimelineViewportFixture::settle();
    auto *surface=managed.presentation();
    const int offset=qRound(managed.headerWidth())-260;
    const auto first=capture(surface,350);
    const auto second=capture(surface,410);
    check(pixel(first,351+offset,70)==Qt::red && pixel(second,411+offset,70)==Qt::red &&
          pixel(second,351+offset,70)==tint && view->scene()==fixture.view->sequence,
          "OpenGate draws the same red line and clears the old position on the same colored scene");
}
}
