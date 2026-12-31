// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkerprojection.h"
#include <QJsonArray>
#include <QElapsedTimer>

namespace Unbound {
// Observe delivered paint regions without forcing a paint or reading the screen.
// Keep the first and last geometry of a motion burst, including the former gap.
class NativeMarkerPaintProbe final : public QObject {
public:
    explicit NativeMarkerPaintProbe(MarkerBoxSession &boxes):boxes(boxes) {
        idle.setSingleShot(true);
        idle.setInterval(160);
        connect(&idle,&QTimer::timeout,this,[this]{flush();});
    }
    ~NativeMarkerPaintProbe() override {detach();}
    void attach(QGraphicsView *view,MarkerPaintLayer *layer) {
        this->view=view;
        this->layer=layer;
        surface=layer->parentWidget();
        surface->installEventFilter(this);
        layer->installEventFilter(this);
    }
    void detach() {
        flush();
        if(surface)surface->removeEventFilter(this);
        if(layer)layer->removeEventFilter(this);
        surface=nullptr;
        layer=nullptr;
        view=nullptr;
        lastCursor={};
        lastMapping.reset();
        lastMask={};
        moved=false;
    }
    void projected(const NativeEditMarkerProjection::Mapping &mapping,bool shortcut) {
        if(!layer || (boxes.empty() && layer->current().markers.isEmpty()))return;
        // A box can appear on a stationary marker after the first projection.
        for(auto frame:boxes.frames()) {
            auto *box=boxes.boxAt(frame);
            if(box && box->parentWidget()==surface && !box->isWindow())box->installEventFilter(this);
        }
        const auto &cursor=layer->current().playhead;
        const bool pan=lastMapping && !(mapping==*lastMapping);
        const auto mask=layer->isHidden()?QRegion{}:layer->mask();
        const auto exposed=lastMask.subtracted(mask);
        lastMask=mask;
        if(!pan && lastMapping && cursor==lastCursor && !moved && exposed.isEmpty())return;
        if(std::exchange(moved,false))++boxMoves;
        if(!idle.isActive()) {
            elapsed.start();
            firstCursor=lastCursor;
            firstMapping=lastMapping.value_or(mapping);
            pendingExposure={};
        }
        pendingExposure+=exposed;
        pendingExposure-=mask;
        lastMapping=mapping;
        lastCursor=cursor;
        if(pan)++pans;
        if(shortcut)++shortcuts;
        else ++full;
        if(elapsed.elapsed()>=1000)flush();
        else idle.start();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::Move && object!=surface && object!=layer)moved=true;
        if(event->type()!=QEvent::Paint || !surface || !layer ||
           (boxes.empty() && layer->current().markers.isEmpty()))return false;
        const auto &region=static_cast<QPaintEvent *>(event)->region();
        if(object==surface) {
            canvasPaint+=region;
            pendingExposure-=region;
        }
        else if(object==layer)tintPaint+=region;
        else if(auto *box=qobject_cast<QWidget *>(object)) {
            if(box->parentWidget()==surface && !box->isWindow())boxPaint+=region.translated(box->pos());
        }
        return false;
    }
private:
    using Mapping=NativeEditMarkerProjection::Mapping;
    MarkerBoxSession &boxes;
    QPointer<QGraphicsView> view;
    QPointer<QWidget> surface;
    QPointer<MarkerPaintLayer> layer;
    QTimer idle;
    QElapsedTimer elapsed;
    std::optional<Mapping> lastMapping;
    Mapping firstMapping{};
    QRegion firstCursor,lastCursor,canvasPaint,tintPaint,boxPaint;
    QRegion lastMask,pendingExposure;
    bool moved=false;
    int pans=0,shortcuts=0,full=0,boxMoves=0;

    static QJsonArray rect(const QRect &r) {
        return {r.x(),r.y(),r.width(),r.height()};
    }
    static QJsonObject region(const QRegion &r) {
        QJsonArray parts;
        for(const auto &part:r) {
            if(parts.size()==12)break;
            parts.append(rect(part));
        }
        return {{"count",r.rectCount()},{"rects",parts}};
    }
    void flush() {
        idle.stop();
        if(layer && surface && view && view->scene() && lastMapping && (pans || shortcuts || full)) {
            const auto &current=layer->current();
            const auto &mapping=*lastMapping;
            const auto origin=surface->mapToGlobal({});
            QJsonArray pins;
            for(auto frame:boxes.frames()) {
                auto *box=boxes.boxAt(frame);
                if(!box || !box->isVisible() || box->isWindow() || box->parentWidget()!=surface)continue;
                const auto covered=box->mask().isEmpty()?QRegion(box->rect()):box->mask();
                QJsonObject pin{{"bounds",rect(box->geometry())},
                    {"holes",region(QRegion(box->rect()).subtracted(covered).translated(box->pos()))}};
                if(const auto layout=boxes.layout(frame);layout && layout->placement==int(MarkerBox::Placement::Pinned)) {
                    pin.insert("marker_frame",frame);
                    pin.insert("pin_frame",layout->frame);
                    if(const auto x=mapping.ruler.position(layout->frame))pin.insert("ruler_x",*x);
                }
                pins.append(pin);
                if(pins.size()==12)break;
            }
            const auto items=view->scene()->items();
            const auto *needle=TimelinePlayhead::needle(items,NativeEditTiming::needleItem(view));
            QString cursorSource;
            const auto live=NativeEditMarkerProjection(view).playhead(items,&cursorSource);
            QJsonObject ruler{{"pixels_per_frame",mapping.ruler.step}};
            if(auto frame=NativeEditTiming::displayedFrame(view)) {
                ruler.insert("frame",*frame);
                if(auto x=mapping.ruler.position(*frame)) {
                    ruler.insert("cursor_x",*x);
                    ruler.insert("in_view",*x>=current.tracks.left() && *x<current.tracks.right()+1);
                }
            }
            logEvent("marker.paint.pan",{
                {"surface",surface->objectName()},{"origin",QJsonArray{origin.x(),origin.y()}},
                {"dpr",surface->devicePixelRatioF()},{"scale",mapping.scale},
                {"tracks",rect(current.tracks)},{"pan_count",pans},{"box_moves",boxMoves},
                {"full",full},{"cursor_only",shortcuts},
                {"start_offset",firstMapping.transform.dx()},{"end_offset",mapping.transform.dx()},
                {"start_scroll",firstMapping.scroll},{"end_scroll",mapping.scroll},
                {"unpainted_exposure",region(pendingExposure)},
                {"needle",bool(needle)},{"cursor_source",cursorSource},{"ruler",ruler},{"start_cursor",region(firstCursor)},
                {"projected_cursor",region(current.playhead)},{"live_cursor",region(live)},
                {"scrollbars",region(current.scrollbars)},{"tint_mask",region(layer->mask())},
                {"boxes",pins},{"canvas_paint",region(canvasPaint)},
                {"tint_paint",region(tintPaint)},{"box_paint",region(boxPaint)}});
        }
        pans=shortcuts=full=boxMoves=0;
        canvasPaint=tintPaint=boxPaint={};
    }
};
}
