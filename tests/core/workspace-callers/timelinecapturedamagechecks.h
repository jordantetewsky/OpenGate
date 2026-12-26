// SPDX-License-Identifier: MIT
#pragma once
#include "timelineviewportfixtures.h"
#include "../../../src/core/timelinecontentviewport.h"

namespace OpenGateTest {
class UpdatingNativePaint : public QGraphicsRectItem {
public:
    UpdatingNativePaint():QGraphicsRectItem(0,0,180,90){setZValue(100);}
    bool change=false;QColor color=Qt::yellow;
    void paint(QPainter *p,const QStyleOptionGraphicsItem *,QWidget *) override {
        p->fillRect(rect(),color);
        if(!change)return;change=false;color=Qt::cyan;update();
        // Native rendering can drain pending model messages while awaiting media.
        // Use public event delivery to emit the actual queued scene notification.
        for(int i=0;i<4;++i)QCoreApplication::sendPostedEvents(scene(),QEvent::MetaCall);
    }
};
template<class Check> void timelineCaptureDamageChecks(Check check) {
    TimelineViewportFixture fixture;
    {
        // A guide can be painted as just a few dots and a red tick. When
        // Resolve only reports the new strip the old one must be retired.
        auto *view=fixture.view;
        auto *guide=view->sequence->addLine(340,80,640,80,QPen(Qt::red,1,Qt::DotLine));
        guide->setZValue(1000);
        Unbound::TimelineMovingDamage moving;
        Unbound::TimelineSceneRenderer renderer;
        const auto source=view->mapToScene(view->viewport()->rect()).boundingRect();
        const auto capture=[&] {
            renderer.render(view->sequence,source,2.,{40.});
            QImage image(source.size().toSize()*2,QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter p(&image);
            renderer.draw(p,source,QRectF(image.rect()));
            return image;
        };
        QList<QRectF> damage;
        moving.observe(*view,view->sequence->items(),damage);
        capture();
        guide->moveBy(0,50);
        damage={guide->sceneBoundingRect()};
        moving.observe(*view,view->sequence->items(),damage);
        for(const auto &rect:damage)renderer.invalidate(rect);
        const auto moved=capture();
        renderer.invalidateAll();
        check(moved==capture(),"a moved horizontal guide leaves no stale dots when only its new bounds are reported");
        delete guide;
    }
    fixture.view->setViewportUpdateMode(QGraphicsView::NoViewportUpdate);
    qobject_cast<QGraphicsView *>(fixture.view->tracksProxy->widget())->setViewportUpdateMode(QGraphicsView::NoViewportUpdate);
    auto item=new UpdatingNativePaint;fixture.view->tracksScene->addItem(item);
    Unbound::TimelineContentViewport viewport(fixture.view,&fixture.timeline);viewport.setGeometry(0,31,900,500);viewport.show();
    auto *cursor = fixture.view->sequence->addRect(
        QRectF(0, 0, 3, 480), Qt::NoPen, QBrush(Qt::red));
    cursor->setZValue(1000);
    auto *tracks = qobject_cast<QGraphicsView *>(fixture.view->tracksProxy->widget());
    for(double factor:{.7,1.,1.47,2.13,3.}) {
        viewport.configure(factor,160,0,true);TimelineViewportFixture::settle();
        item->color=Qt::yellow;item->change=true;item->update();TimelineViewportFixture::settle();
        auto layer=viewport.presentation();layer->grab();TimelineViewportFixture::settle();
        const auto image=layer->grab().toImage();const auto at=QPointF((viewport.headerWidth()+40)*factor,65*factor)*image.devicePixelRatioF();
        check(item->color==Qt::cyan && image.pixelColor(at.toPoint())==QColor(Qt::cyan),
              "native model damage emitted during raster capture is retained and presented on the next frame without resize or maximize");
        cursor->setX(310);
        TimelineViewportFixture::settle();
        layer->grab();
        {
            // A native cursor has moved but only the new viewport strip is dirtied.
            QSignalBlocker block(fixture.view->sequence);
            cursor->setX(344);
            TimelineViewportFixture::settle();
            block.unblock();
            fixture.view->sequence->changed({cursor->sceneBoundingRect()});
            TimelineViewportFixture::settle();
            const auto frame = layer->grab().toImage();
            auto atCursor = [&](double x) {
                return frame.pixelColor((QPointF((viewport.headerWidth()+x-260)*factor,
                    70*factor)*frame.devicePixelRatioF()).toPoint());
            };
            check(atCursor(311)!=QColor(Qt::red) && atCursor(345)==QColor(Qt::red),
                  "new-position-only scene damage erases the old playhead strip");
        }
        item->color=Qt::green;
        QEvent ready(QEvent::UpdateRequest);
        QApplication::sendEvent(tracks->viewport(),&ready);
        TimelineViewportFixture::settle();
        const auto media=layer->grab().toImage();
        check(media.pixelColor(at.toPoint())==QColor(Qt::green),
              "an independent nested media update reaches the timeline without a resize or pause");
    }
}
}
