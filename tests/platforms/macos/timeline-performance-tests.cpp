// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QThread>
#include <cstdio>
#include "../../../src/core/timelinecontentviewport.h"
#include "../../../src/core/latencystats.h"
#include "../../core/workspace-callers/timelineviewportfixtures.h"
#include "../../core/workspace-callers/trackheightdamagechecks.h"
#include "../../core/workspace-callers/timelinedividerchecks.h"

class DenseClip : public QGraphicsItem {
public:
    static quint64 paints;
    QRectF boundingRect() const override {return {0,0,28,36};}
    void paint(QPainter *p,const QStyleOptionGraphicsItem *,QWidget *) override {
        ++paints;p->fillRect(boundingRect(),QColor(35,90,115));
        p->setPen(QColor(90,150,170));
        for(int i=0;i<14;++i)p->drawLine(QPointF(i*2,7),QPointF(i*2,12+(i%7)*2));
        p->setPen(Qt::white);p->drawText(QPointF(2,33),"clip");
    }
};
quint64 DenseClip::paints=0;
class PaintOnlyDrag : public QGraphicsRectItem {
public:
    explicit PaintOnlyDrag(QWidget *viewport):QGraphicsRectItem(0,0,180,90),viewport(viewport){setZValue(100);}
    QColor color=Qt::green;int changes=0;
    void paint(QPainter *p,const QStyleOptionGraphicsItem *,QWidget *) override {p->fillRect(rect(),color);}
protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {event->accept();}
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override {color=(++changes%2)?Qt::magenta:Qt::green;viewport->update();event->accept();}
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override {event->accept();}
private:
    QWidget *viewport;
};
class PaintCounter : public QObject {
public:
    int count=0;
    bool eventFilter(QObject *,QEvent *event) override {if(event->type()==QEvent::Paint)++count;return false;}
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir temporary;
    if (!OpenGateTest::trackHeightDamageChecks()) { std::fprintf(stderr, "FAIL track height damage\n"); return 1; }
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temporary.path().toUtf8());
    QJsonObject results{{"kind","synthetic Qt Timeline UI workload; no media decoding or native GPU playback"}};
    const int rowCount = qBound(24, qEnvironmentVariableIntValue("OPENGATE_DENSE_TRACKS"), 80);
    for(double factor:{.7,1.,1.47,2.13,3.}) {
        if(qEnvironmentVariableIsSet("OPENGATE_DIVIDER_ONLY") && factor!=1.)continue;
        OpenGateTest::TimelineViewportFixture fixture;fixture.timeline.resize(1440,900);
        for(int row=0;row<rowCount;++row)for(int clip=0;clip<120;++clip) {
            auto item=new DenseClip;item->setPos(clip*32,row*40);fixture.view->tracksScene->addItem(item);
        }
        fixture.view->tracksScene->setSceneRect(0, 0, 4000, qMax(400, rowCount * 40));
        auto paintOnly=new PaintOnlyDrag(fixture.view->viewport());fixture.view->tracksScene->addItem(paintOnly);
        Unbound::TimelineContentViewport viewport(fixture.view,&fixture.timeline);
        viewport.setGeometry(0,31,1440,850);viewport.show();viewport.configure(factor,240,0,true);
        auto layer=viewport.presentation();
        auto playhead=new QGraphicsRectItem(0,0,2,fixture.view->viewport()->height());
        playhead->setBrush(Qt::red);playhead->setPen(Qt::NoPen);playhead->setZValue(1000);
        fixture.view->sequence->addItem(playhead);playhead->setX(300);
        OpenGateTest::TimelineViewportFixture::settle();
        QImage canvas(layer->size()*layer->devicePixelRatioF(),QImage::Format_ARGB32_Premultiplied);
        canvas.setDevicePixelRatio(layer->devicePixelRatioF());canvas.fill(Qt::black);
        auto paint=[&](QRegion region) {QPainter p(&canvas);layer->render(&p,QPoint(),region);};
        for(int i=0;i<3;++i)paint(layer->rect());
        Unbound::LatencyStats exposes,moves,inputs,loops;quint64 exposePaints=0,movePaints=0;
        const auto exposedBefore=DenseClip::paints;
        for(int i=0;i<20;++i) {QElapsedTimer timer;timer.start();paint(layer->rect());exposes.add(timer.nsecsElapsed());}
        exposePaints=DenseClip::paints-exposedBefore;
        const auto movingBefore=DenseClip::paints;
        for(int i=0;i<40;++i) {
            QElapsedTimer whole;whole.start();
            const double previous=playhead->x();playhead->setX(300+i*2);
            for(int event=0;event<3;++event)QApplication::processEvents();
            const int left=qFloor((qMin(previous,playhead->x())-260+viewport.headerWidth()-4)*factor);
            const int right=qCeil((qMax(previous,playhead->x())-260+viewport.headerWidth()+7)*factor);
            QElapsedTimer timer;timer.start();paint(QRect(left,0,right-left,layer->height()));moves.add(timer.nsecsElapsed());loops.add(whole.nsecsElapsed());
        }
        movePaints=DenseClip::paints-movingBefore;
        const QPointF point((viewport.headerWidth()+40)*factor,65*factor);
        for(int i=0;i<300;++i) {
            QMouseEvent event(QEvent::MouseMove,point,layer->mapToGlobal(point.toPoint()),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
            QElapsedTimer timer;timer.start();QApplication::sendEvent(layer,&event);inputs.add(timer.nsecsElapsed());
        }
        Unbound::LatencyStats panning;
        PaintCounter layerPaints;layer->installEventFilter(&layerPaints);
        const auto panClipBefore=DenseClip::paints;
        auto tracks=qobject_cast<QGraphicsView *>(fixture.view->tracksProxy->widget());
        for(int i=0;i<20;++i) {
            QElapsedTimer timer;timer.start();tracks->horizontalScrollBar()->setValue(i*8);
            for(int event=0;event<3;++event)QApplication::processEvents();
            paint(layer->rect());panning.add(timer.nsecsElapsed());
        }
        const auto panPaintCount=layerPaints.count;const auto panClipCount=DenseClip::paints-panClipBefore;
        tracks->horizontalScrollBar()->setValue(0);OpenGateTest::TimelineViewportFixture::settle();paint(layer->rect());
        Unbound::LatencyStats drag;int currentDragFrames=0;
        QMouseEvent down(QEvent::MouseButtonPress,point,layer->mapToGlobal(point.toPoint()),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(layer,&down);
        for(int i=0;i<20;++i) {
            const auto at=point+QPointF(i%10,0);QElapsedTimer timer;timer.start();
            QMouseEvent move(QEvent::MouseMove,at,layer->mapToGlobal(at.toPoint()),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(layer,&move);
            for(int event=0;event<3;++event)QApplication::processEvents();
            paint(layer->rect());drag.add(timer.nsecsElapsed());
            if(canvas.pixelColor((point*canvas.devicePixelRatioF()).toPoint())==paintOnly->color)++currentDragFrames;
        }
        QMouseEvent up(QEvent::MouseButtonRelease,point,layer->mapToGlobal(point.toPoint()),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);QApplication::sendEvent(layer,&up);
        Unbound::LatencyStats resizing,resizeDispatch,resizeDrain,resizeCapture;const auto resizePaintsBefore=DenseClip::paints;
        for(int i=0;i<40;++i) {
            QElapsedTimer timer;timer.start();viewport.resize(1400+i%20,820+i%10);
            const auto dispatched=timer.nsecsElapsed();resizeDispatch.add(dispatched);
            for(int event=0;event<3;++event)QApplication::processEvents();
            const auto drained=timer.nsecsElapsed();resizeDrain.add(drained-dispatched);
            canvas=QImage(layer->size()*layer->devicePixelRatioF(),QImage::Format_ARGB32_Premultiplied);
            canvas.setDevicePixelRatio(layer->devicePixelRatioF());paint(layer->rect());
            const auto completed=timer.nsecsElapsed();resizing.add(completed);resizeCapture.add(completed-drained);
        }
        QJsonArray budgets;
        for(double fps:{23.976,24.,25.,29.97,30.,50.,59.94,60.,100.,119.88,120.,144.,240.})
            budgets.append(QJsonObject{{"fps",fps},{"budget_ms",1000./fps},{"measured_ui_p95_budget_share",loops.summary()["p95_ms"].toDouble()*fps/1000.}});
        QJsonObject row{{"scale",factor},{"display",QJsonArray{layer->width(),layer->height()}},{"dpr",layer->devicePixelRatioF()},
            {"dense_clips",rowCount*120},{"header_width_source_units",240},{"expose",exposes.summary()},{"playhead",moves.summary()},{"event_loop_and_paint",loops.summary()},{"input",inputs.summary()},{"panning",panning.summary()},{"paint_only_drag",drag.summary()},{"current_drag_frames",currentDragFrames},{"drag_state_changes",paintOnly->changes},{"pan_layer_paints",panPaintCount},{"pan_clip_paints",double(panClipCount)},
            {"expose_clip_paints",double(exposePaints)},{"playhead_clip_paints",double(movePaints)},{"frame_budgets",budgets}};
        row["resize_event_loop_and_paint"]=resizing.summary();
        row["resize_dispatch"]=resizeDispatch.summary();row["resize_event_drain"]=resizeDrain.summary();row["resize_forced_capture"]=resizeCapture.summary();
        row["resize_clip_paints"]=double(DenseClip::paints-resizePaintsBefore);
        if(factor==1. && (!OpenGateTest::measureHeaderDivider(viewport) ||
                          !OpenGateTest::measureTimelineDivider(viewport,false) ||
                          !OpenGateTest::measureTimelineDivider(viewport,true))) {
            std::fprintf(stderr,"FAIL: divider did not settle at the native final size\n");
            return 1;
        }
        if (factor == 1.) {
            Unbound::LatencyStats scaling;
            for (double next : {.85, 1.25, 1.75, 1., 1.5, .85, 1.25, 1.75, 1., 1.5}) {
                QElapsedTimer timer; timer.start(); viewport.configure(next, 240, 0, true);
                for (int event = 0; event < 3; ++event) QApplication::processEvents();
                canvas = QImage(layer->size() * layer->devicePixelRatioF(), QImage::Format_ARGB32_Premultiplied);
                canvas.setDevicePixelRatio(layer->devicePixelRatioF()); paint(layer->rect());
                scaling.add(timer.nsecsElapsed());
            }
            row["ui_scale_change"] = scaling.summary();
            std::printf("%d-track OpenGate UI scale change p95 %.3f ms\n", rowCount, scaling.summary()["p95_ms"].toDouble());
        }
        results[QString::number(factor)]=row;
        std::printf("scale %.2f resize p95 %.3f ms max %.3f ms\n",factor,
            resizing.summary()["p95_ms"].toDouble(),resizing.summary()["max_ms"].toDouble());
        std::printf("scale %.2f expose p95 %.3f ms moving p95 %.3f ms loop p95 %.3f ms input p95 %.3f ms pan p95 %.3f ms drag %.3f ms current frames %d/20 clip-paints %llu/%llu pan paints %d clips %llu\n",factor,
            exposes.summary()["p95_ms"].toDouble(),moves.summary()["p95_ms"].toDouble(),loops.summary()["p95_ms"].toDouble(),inputs.summary()["p95_ms"].toDouble(),panning.summary()["p95_ms"].toDouble(),
            drag.summary()["p95_ms"].toDouble(),currentDragFrames,static_cast<unsigned long long>(exposePaints),static_cast<unsigned long long>(movePaints),panPaintCount,static_cast<unsigned long long>(panClipCount));
    }
    const auto output=qEnvironmentVariable("OPENGATE_PERF_OUTPUT");
    if(!output.isEmpty()) {QSaveFile file(output);if(!file.open(QIODevice::WriteOnly))return 2;file.write(QJsonDocument(results).toJson());if(!file.commit())return 2;}
    return 0;
}
