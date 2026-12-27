// SPDX-License-Identifier: MIT
#include "../../../src/core/timelineeditheaderinput.h"
#include "../../../src/core/nativetimelineclippaint.h"
#include "../../core/workspace-callers/timelineviewportfixtures.h"
#include <cassert>
#include <cstdio>

using namespace Unbound;
using namespace OpenGateTest;

static void exercise(bool scaled) {
    TimelineViewportFixture fixture;
    auto *view=fixture.view;
    auto *host=scaled?new TimelineContentViewport(view,&fixture.timeline):nullptr;
    if(host) {
        fixture.layout->addWidget(host);
        host->show();
        host->configure(1.25,260,0,true);
    }
    TimelineViewportFixture::settle();
    auto *surface=TimelineContentViewport::displayFor(view);
    auto layout=TimelineTrackHeaderLayout::discover(view);
    layout.configure(surface->size(),0,0,true);
    auto rows=layout.nativeHeaderRows;
    std::sort(rows.begin(),rows.end(),[](const auto &a,const auto &b){
        return a.viewportBounds.top()<b.viewportBounds.top();
    });
    assert(rows.size()==3);
    TimelineEditHeaderInput input;
    TimelineEditLaneSelection selection;
    const QStringList keys{"V3","V2","V1"};
    selection.sync(view->scene(),keys);
    QVector<TimelineEditHeaderInput::Row> targets;
    for(int i=0;i<rows.size();++i) {
        const auto bounds=host?host->laneTrackBounds(rows[i].header):
            TimelineLaneHeaderSpace::trackBounds(layout,rows[i].header,1.);
        targets.append({keys[i],bounds,rows[i]});
    }
    const auto tracks=host?host->visibleTracks():QRect(260,40,surface->width()-260,surface->height()-52);
    const auto blank=host?host->blankLaneHeaderSpace():TimelineLaneHeaderSpace::blankHeaderSpace(layout,1.);
    input.synchronize(*view,targets,tracks,blank);
    const auto pointer=[&](QEvent::Type type,QPoint at,Qt::KeyboardModifiers modifiers=Qt::NoModifier){
        const auto button=type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton;
        const auto held=type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton;
        QMouseEvent event(type,at,surface->mapToGlobal(at),button,held,modifiers);
        input.observe(surface,event,selection);
        QApplication::sendEvent(surface,&event);
    };
    const auto click=[&](QPoint at,Qt::KeyboardModifiers modifiers=Qt::NoModifier){
        pointer(QEvent::MouseButtonPress,at,modifiers);
        pointer(QEvent::MouseButtonRelease,at,modifiers);
    };
    const auto point=[&](int row,int x,int y){
        const double scale=host?host->contentScale():1.;
        return targets[row].bounds.topLeft()+QPoint(qRound(x*scale),qRound(y*scale));
    };
    const auto first=point(0,155,45),last=point(2,155,45);
    // Keep a painted lane, a native clip and the cursor visible during
    // every step of the Original Edit sweep, including its reversal.
    QPointer<NativeTimelineClipPaint> overlay;
    QImage baseline;
    const QRect body(260,40,480,206);
    if(!scaled) {
        const QColor background(35,35,38);
        const QRectF lane(260,40,480,206);
        auto *fill=view->scene()->addRect(lane,Qt::NoPen,background);
        fill->setZValue(-10);
        view->tracksScene->addRect(50,10,100,40,Qt::NoPen,Qt::green);
        view->scene()->addRect(520,40,3,206,Qt::NoPen,Qt::red)->setZValue(100);
        ColorPreset yellow;
        yellow.color=Qt::yellow;
        auto *paint=TimelineLanePresentation::ensure(view);
        paint->publish(view->scene(),{{lane,lane,background,{yellow,21,{}}}});
        overlay=new NativeTimelineClipPaint(view);
        TimelineViewportFixture::settle();
        baseline=surface->grab(body).toImage();
        assert(!baseline.isNull() && overlay->isVisible() && overlay->mask().contains(body.center()));
        const auto sample=[&](QPoint at){return baseline.pixelColor((QPointF(at)*baseline.devicePixelRatio()).toPoint());};
        assert(sample({100,25})==QColor(Qt::green) && sample({261,50})==QColor(Qt::red));
    }
    click(first);
    assert(selection.keys()==QStringList{"V3"});
    click(point(0,232,12));
    assert(fixture.view->lastControl->clicks==1 && selection.keys()==QStringList{"V3"});
    click(point(0,24,10));
    assert(view->blue->clicks==1 && selection.keys()==QStringList{"V3"});
    click(point(1,65,12));
    assert(selection.keys()==QStringList{"V3"});
    click(last,Qt::ShiftModifier);
    assert(selection.keys()==keys && selection.context("V2").keys()==keys);
    click(tracks.center());
    assert(selection.keys().isEmpty());
    pointer(QEvent::MouseButtonPress,first);
    pointer(QEvent::MouseMove,point(1,65,12));
    assert(selection.keys()==QStringList({"V3","V2"}));
    auto *band=surface->findChild<QWidget *>("openGateTrackSelectionBand");
    assert(band && band->isVisible() && band->testAttribute(Qt::WA_TransparentForMouseEvents));
    pointer(QEvent::MouseMove,last);
    assert(selection.keys()==keys);
    pointer(QEvent::MouseButtonRelease,last);
    assert(!band->isVisible() && selection.context("V1").keys()==keys);
    if(!scaled) {
        pointer(QEvent::MouseButtonPress,last);
        for(int row:{1,0,1,2,1,0}) {
            pointer(QEvent::MouseMove,point(row,155,45));
            TimelineViewportFixture::settle();
            assert(overlay && surface->isVisible() && surface->grab(body).toImage()==baseline);
        }
        pointer(QEvent::MouseButtonRelease,first);
        TimelineViewportFixture::settle();
        assert(surface->grab(body).toImage()==baseline);
        assert(!band->isVisible());
        click(first);
        click(last,Qt::ShiftModifier);
    }
    pointer(QEvent::MouseButtonPress,point(1,65,12));
    pointer(QEvent::MouseMove,last);
    pointer(QEvent::MouseButtonRelease,last);
    assert(selection.keys()==keys && !band->isVisible());
    click(blank.center());
    assert(selection.keys().isEmpty() && !input.active());
    click(first);
    click(last,Qt::ControlModifier);
    assert(selection.keys()==QStringList({"V3","V1"}));
    assert(!surface->findChild<QWidget *>("openGateLaneSelectionButton"));
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    exercise(false);
    exercise(true);
    std::puts("PASS: direct header selection, controls, range, toggle, sweep and click-away in both Edit layouts.");
}
