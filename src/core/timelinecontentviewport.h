// SPDX-License-Identifier: MIT
#pragma once
#include <QResizeEvent>
#include <QLineEdit>
#include <QScopedValueRollback>
#include <QtCore/qscopeguard.h>
#include "timelinescenerenderer.h"
#include "timelineclipcolorpaint.h"
#include "timelineclipcolorpreview.h"
#include "timelinelanepresentation.h"
#include "timelinelaneheaderspace.h"
#include "timelinetrackheaderlayout.h"
#include "timelinetrackheadercontrols.h"
#include "timelineinputrouter.h"
#include "timelinetrackheightdamage.h"
#include "timelinesceneupdates.h"
#include "timelinecommandpaintevidence.h"
#include "timelinepainttiming.h"
#include "timelinedragpaintprobe.h"
#include "timelinelayouttiming.h"
#include "panelresizeparticipant.h"

namespace Unbound {
// Present one live native Timeline view. The original scene/model/input handlers
// remain in place; only backing resolution and the header's presentation change.
class TimelineContentViewport : public QWidget, public PanelResizeParticipant {
public:
    TimelineContentViewport(QGraphicsView *nativeView, QWidget *owner)
        : QWidget(owner), view(nativeView), layer(new Layer(this)), controls(layer) {
        setObjectName("openGateTimelineContentViewport");
        setProperty("openGateChrome", true);
        setMinimumSize(0, 0);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        layer->setObjectName("openGateTimelineContentLayer");
        // An opaque native child remains above the original GPU viewport.
        layer->setAttribute(Qt::WA_NativeWindow);
        layer->setAttribute(Qt::WA_OpaquePaintEvent);
        // Qt can preserve the shared top-left pixels during a live resize.
        // The moving footer and newly exposed area are damaged explicitly.
        layer->setAttribute(Qt::WA_StaticContents);
        resizeRefresh.setSingleShot(true);
        resizeRefresh.setTimerType(Qt::PreciseTimer);
        connect(&resizeRefresh,&QTimer::timeout,this,[this]{arrange();});
        nativeView->setParent(this);
        nativeView->show();
        input = new TimelineInputRouter(layer, view->viewport(), [this](QPointF point) {
            return nativePoint(point);
        }, [this] { return factor; });
        dragPaintProbe = new TimelineDragPaintProbe(*layer);
        controls.divider->moved = [this](double delta) {
            const auto before=geometry.nominalWidth;
            requestedWidth=before/geometry.ratio+delta/headerScale();
            configureGeometry();
            requestedWidth=geometry.nominalWidth/geometry.ratio;
            if(geometry.nominalWidth==before)return;
            headerChanged=true;
            if(!renderer.revision() || geometry.needsNewFrame()) {
                arrange();
                return;
            }
            // The header moves over the existing raster. Preserve the native
            // clip and scroll geometry until the final divider position.
            arrangeControls();
            input->geometryChanged();
            layer->update();
        };
        controls.divider->finished = [this] {
            if(!headerChanged)return;
            headerChanged=false;
            arrange();
            notify();
        };
        connect(controls.bar, &QScrollBar::valueChanged, this, [this](int value) {
            requestedOffset = value / headerScale();
            arrange();
            notify();
        });
        connect(controls.pin, &QToolButton::toggled, this, [this](bool value) {
            pinned = value;
            arrange();
            notify();
        });
        controls.value=[this]{return headerScale();};controls.maximum=[this]{return factor;};
        controls.set=[this](double value) {
            if(value!=0. && (!qIsFinite(value) || value<.7 || value>factor))return;
            requestedHeaderScale=value;arrange();notify();
        };
        lanes=TimelineLanePresentation::ensure(view);
        renderer.paintNative=[this](QPainter *p,const std::function<void(QPainter *)> &native,const QRectF &area){
            clipPaint.renderProjected(view, p, native, laneBackground, lanes, area);
        };
        updates=new TimelineSceneUpdates(view,this);
        updates->trackGeometryChanged=[this]{if(lanes)lanes->invalidateGeometry();};
        if (lanes)
            lanes->subscribe(this, [this](const QList<QRectF> &damage) {
                if (updates->damaged) updates->damaged(damage);
            });
        TimelineClipColorPreview::ensure(view);
        updates->suspended=[this]{if(!rendering)renderer.releasePixels();};
        updates->capturing=[this]{return rendering;};
        updates->headerMovesWithTime=[this]{return !pinned;};
        updates->commandObserved=[this](const QString &source){evidence.requested(source,renderer.revision());};
        updates->layoutChanged=[this]{
            if(lanes)lanes->invalidateGeometry();
            if(!arranging && !rendering)arrange();
        };
        updates->damaged=[this](const QList<QRectF> &rects) {
            if(rects.isEmpty() && lanes)lanes->invalidateGeometry();
            if(rects.isEmpty()){renderer.invalidateAll();updates->schedulePaint(QRegion(layer->rect()));return;}
            QRegion visible;
            for(const auto &rect:rects) {
                if(!rect.isValid()){renderer.invalidateAll();updates->schedulePaint(QRegion(layer->rect()));return;}
                renderer.invalidate(rect);
                visible+=geometry.presentationDamage(view->viewportTransform().mapRect(TimelineSceneRenderer::damageBounds(rect)),factor,presentationSlices);
            }
            if(!visible.isEmpty())updates->schedulePaint(visible);
        };
        if(auto bindings=TimelineClipColorBindings::find(view)) {
            bindings->setProjectedSurface(layer);
            bindings->subscribe(updates,[this](const QList<QRectF> &damage){
                if(updates->damaged)updates->damaged(damage);
            });
        }
        updates->repaint=[this]{if(!arranging)updates->schedulePaint(QRegion(layer->rect()));};
        updates->paintReady=[this](const QRegion &region){layer->update(region);};
        input->beforePointer = [this](const QMouseEvent &event, QPointF point) {
            if (view) trackHeightDamage.beforePointer(event, point, *view, geometry);
        };
        input->edited=[this](QEvent::Type type){
            const auto damage = view ? trackHeightDamage.afterPointer(type, *view) : std::nullopt;
            if (damage && updates->damaged) updates->damaged({*damage});
            else updates->commandCompleted();
            if(type==QEvent::Drop && updates->commandObserved)updates->commandObserved(QStringLiteral("native-timeline-drop"));
        };
        updates->refresh();
        layer->show();
    }
    ~TimelineContentViewport() override {
        updates->stop();
        input->edited={}; input->beforePointer={};
        disconnect(controls.bar,nullptr,this,nullptr);
        disconnect(controls.pin,nullptr,this,nullptr);
        controls.retire();changed={};layer->retire();
    }
    std::function<void()> changed;
    void dividerResize(bool active) override {
        resizing=active;
        if(!active && resizeRefresh.isActive())arrange();
    }
    void configure(double value, double width, double offset, bool pin,double header=0.) {
        factor = value;
        requestedWidth = width;
        requestedOffset = offset;
        pinned = pin;
        requestedHeaderScale=header;
        arrange();
    }
    double headerWidth() const { return geometry.width; }
    double retainedHeaderWidth() const { return requestedWidth; }
    double headerOffset() const { return geometry.offset; }
    bool headerPinned() const { return pinned; }
    double headerScalePreference() const {return requestedHeaderScale;}
    double contentScale() const {return factor;}
    double headerScale() const {return requestedHeaderScale>0.?qMin(requestedHeaderScale,factor):factor;}
    QGraphicsView *nativeView() const { return view; }
    QPointF nativePoint(QPointF point) const {
        return geometry.toNative(point / factor, presentationSlices);
    }
    QWidget *presentation() const { return layer; }
    // Native focus stays on the sequence view even when its sibling
    // presentation covers the native viewport.
    static QWidget *displayFor(QGraphicsView *view) {
        if(!view)return nullptr;
        if(auto *host=dynamic_cast<TimelineContentViewport *>(view->parentWidget()))
            return host->presentation();
        return view->viewport();
    }
    QRect visibleTracks() const {
        const int left = qRound(geometry.width * factor);
        const int bottom = qRound(geometry.footer.top() * factor);
        const int top = geometry.sectionTops.isEmpty() ? 0 : qRound(geometry.firstTrackTop * factor);
        return layer->rect().intersected(QRect(left, top, layer->width()-left, bottom-top));
    }
    QRegion projectBounds(const QRectF &sceneBounds) const {
        return geometry.presentationDamage(view->viewportTransform().mapRect(sceneBounds),
                                           factor,presentationSlices);
    }
    QRegion projectGlyph(const QRectF &sceneBounds) const {
        return geometry.project(view->viewportTransform().mapRect(sceneBounds),
                                factor,presentationSlices,false);
    }
    // Gradient coordinates extend past the viewport even when the visible
    // raster is cropped at the track header or the right edge.
    QRectF unclippedTrackBounds(const QRectF &sceneBounds) const {
        auto bounds=view->viewportTransform().mapRect(sceneBounds);
        bounds.translate(geometry.width-geometry.nativeWidth,0);
        return {bounds.topLeft()*factor,bounds.size()*factor};
    }
    QRect laneTrackBounds(QGraphicsObject *header) const {
        return TimelineLaneHeaderSpace::trackBounds(geometry, header, factor);
    }
    QRect blankLaneHeaderSpace() const {
        return TimelineLaneHeaderSpace::blankHeaderSpace(geometry, factor);
    }
    QRect laneSelectionSpace(QGraphicsObject *header) const {
        return view ? TimelineLaneHeaderSpace::selectionSpace(geometry, *view, header, factor) : QRect{};
    }
    QRect laneControlsSpace(QGraphicsObject *header, QSize controlsSize) const {
        return TimelineLaneHeaderSpace::available(geometry, header, factor, controlsSize);
    }
    bool dispatchPointerShortcut(QObject *receiver,QEvent *event) {
        return input->dispatchPointerShortcut(receiver,event);
    }
protected:
    void resizeEvent(QResizeEvent *event) override {
        QWidget::resizeEvent(event);
        if(!resizing || !renderer.revision() || presentationSlices.isEmpty()) {
            arrange();
            return;
        }
        // A periodic native resize repaints every visible clip mid-gesture.
        // Keep the live scene at its current size until the pointer pauses.
        const auto oldFooter=geometry.footer;
        const auto oldWidth=geometry.width;
        configureGeometry();
        layer->setGeometry(rect());
        if(oldWidth!=geometry.width || geometry.needsNewFrame()) {
            arrange();
            return;
        }
        const auto footerPixels=[this](const QRectF &footer) {
            return QRectF(footer.topLeft()*factor,footer.size()*factor).toAlignedRect();
        };
        QRegion exposed=QRegion(rect()).subtracted(QRect(QPoint(),event->oldSize()));
        exposed+=footerPixels(oldFooter);
        exposed+=footerPixels(geometry.footer);
        layer->update(exposed);
        arrangeControls();
        resizeRefresh.start(50);
    }
private:
    class Layer : public QWidget {
    public:
        explicit Layer(TimelineContentViewport *owner) : QWidget(owner), owner(owner) {}
        void retire() { owner=nullptr;hide(); }
    protected:
        void paintEvent(QPaintEvent *event) override { if(owner)owner->paint(this,event->region()); }
    private:
        TimelineContentViewport *owner;
    };
    void notify() { if (changed) changed(); }
    void arrange() {
        if(rendering){if(updates)updates->geometryInvalidated();return;}
        if (arranging || !view || !view->scene() || width() <= 0 || height() <= 0)
            return;
        QScopedValueRollback<bool> guard(arranging, true);
        resizeRefresh.stop();
        TimelineLayoutTiming::Sample timing(layoutTiming);
        layer->setGeometry(rect());
        // Use the same item list for header discovery and resize anchors.
        // Re-sample after a native resize, which can replace scene items.
        auto items = view->scene()->items();
        geometry = TimelineTrackHeaderLayout::discover(view,items);
        if (geometry.nativeWidth <= 0.) {
            view->setGeometry(0, 0, qMax(1, qRound(width() / factor)), qMax(1, qRound(height() / factor)));
            items = view->scene()->items();
            geometry = TimelineTrackHeaderLayout::discover(view,items);
        }
        if(geometry.nativeWidth>0.) {
            const double headerMinimum=(pinned?controls.minimumWidth:controls.footerControlsWidth)/factor;
            setMinimumSize(qCeil((headerMinimum+geometry.minimumBodyWidth)*factor),qCeil(geometry.minimumHeight*factor));
            layer->setGeometry(rect());
        } else setMinimumSize(0,0);
        configureGeometry();
        const auto frame = view->size() - view->viewport()->size();
        const int nativeWidth = qMax(1, qCeil(width() / factor + geometry.nativeWidth - geometry.width)) + frame.width();
        const double nativeFooter=geometry.horizontalBar.isEmpty()?0.:geometry.horizontalBar.height();
        const QRect target(0, 0, nativeWidth,
            qMax(1,qCeil((height()-controls.footerHeight)/factor+nativeFooter))+frame.height());
        const bool resizeNative = view->geometry() != target;
        QList<QPair<QPointer<QGraphicsView>, QGraphicsView::ViewportAnchor>> anchors;
        if (resizeNative) {
            anchors.append({view, view->resizeAnchor()});
            for (auto item : items) {
                auto proxy = qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
                auto nested = proxy ? qobject_cast<QGraphicsView *>(proxy->widget()) : nullptr;
                if (nested) anchors.append({nested, nested->resizeAnchor()});
            }
            for (const auto &entry : anchors) if (entry.first) entry.first->setResizeAnchor(QGraphicsView::NoAnchor);
        }
        timing.prepared();
        if (resizeNative) view->setGeometry(target);
        timing.nativeResized();
        if (resizeNative) {
            for (const auto &entry : anchors) if (entry.first) entry.first->setResizeAnchor(entry.second);
            items = view->scene()->items();
            geometry = TimelineTrackHeaderLayout::discover(view,items);
            configureGeometry();
        }
        updates->geometryObserved(items);
        arrangeControls();
        timing.mapped();
        input->geometryChanged();
        // The presentation layer is already above the native viewport in the
        // steady state. Reassert the order only if a sibling changed it.
        const auto siblings=findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly);
        if(!siblings.isEmpty() && siblings.last()!=layer)layer->raise();
        layer->update();
    }
    void arrangeControls() {
        controls.arrange(qRound(geometry.width * factor), height(), qMax(0,height()-controls.footerHeight),
                         headerScale(), geometry.offset, geometry.maximumOffset(), pinned);
    }
    void configureGeometry() {
        geometry.configure(QSizeF(width()/factor,height()/factor),requestedWidth,requestedOffset,pinned,
            controls.footerHeight/factor,headerScale()/factor,controls.minimumWidth/factor,controls.footerControlsWidth/factor);
        presentationSlices = geometry.slices();
    }
    void paint(QWidget *surface,const QRegion &region) {
        if(rendering){updates->schedulePaint(region);return;}
        TimelineSceneRenderer::CaptureStats capture;
        QElapsedTimer dragPaint;
        if (dragPaintProbe->measuring()) dragPaint.start();
        updates->presented(region);
        QPainter painter(surface);
        painter.fillRect(surface->rect(), palette().window());
        if (!view || !view->scene() || rendering)
            return;
        const auto resume=qScopeGuard([this]{updates->captureFinished();});
        QScopedValueRollback<bool> guard(rendering, true);
        const auto source = view->mapToScene(view->viewport()->rect()).boundingRect();
        const double backing = factor * surface->devicePixelRatioF();
        TimelinePaintTiming::Sample timing(paintTiming);
        if(!renderer.render(view->scene(),source,backing,geometry.sectionTops,
            dragPaint.isValid() ? &capture : nullptr))return;
        timing.sceneRendered();
        if(evidence.waiting() && !renderer.pendingDamage())evidence.presented(renderer.revision(),renderer.sampledFingerprint(),factor,headerScale(),view);
        for(const auto &slice:presentationSlices) {
            const QRectF destination(slice.target.topLeft()*factor,slice.target.size()*factor);
            if(!region.intersects(destination.toAlignedRect().adjusted(-1,-1,1,1)))continue;
            if(slice.background){painter.fillRect(destination,renderer.backgroundColor(slice.source,palette().window().color()));continue;}
            painter.setRenderHint(QPainter::SmoothPixmapTransform,slice.target.width()<slice.source.width());
            renderer.draw(painter,slice.source,destination,region);
        }
        for(auto editor:view->viewport()->findChildren<QLineEdit *>()) {
            if(!editor->isVisible())continue;
            updates->watchEditor(editor);
            const QRectF bounds(editor->mapTo(view->viewport(),QPoint()),editor->size());
            if (!geometry.presentationDamage(bounds,factor,presentationSlices).intersects(region)) continue;
            QImage image(QSize(qCeil(editor->width()*backing),qCeil(editor->height()*backing)),QImage::Format_ARGB32_Premultiplied);
            if(image.isNull())continue;
            image.setDevicePixelRatio(backing);image.fill(Qt::transparent);
            {QPainter native(&image);editor->render(&native);}
            for(const auto &slice:presentationSlices) {
                const auto hit=bounds.intersected(slice.source);if(hit.isEmpty())continue;
                const double x=slice.target.width()/slice.source.width(),y=slice.target.height()/slice.source.height();
                const auto at=slice.target.topLeft()+QPointF((hit.left()-slice.source.left())*x,(hit.top()-slice.source.top())*y);
                painter.drawImage(QRectF(at*factor,QSizeF(hit.width()*x*factor,hit.height()*y*factor)),image,
                    QRectF((hit.topLeft()-bounds.topLeft())*backing,hit.size()*backing));
            }
        }
        if (dragPaint.isValid())
            dragPaintProbe->painted(dragPaint.nsecsElapsed(), capture.pixels, capture.canvasPixels,
                capture.regions, capture.sceneRenders, lanes && !lanes->current().isEmpty());
    }
    QPointer<QGraphicsView> view;
    TimelineDragPaintProbe *dragPaintProbe = nullptr;
    TimelineSceneRenderer renderer;
    TimelineClipColorPaint clipPaint;
    LaneBackgroundReplay laneBackground;
    QPointer<TimelineLanePresentation> lanes;
    TimelineCommandPaintEvidence evidence;
    TimelinePaintTiming paintTiming;
    TimelineLayoutTiming layoutTiming;
    TimelineSceneUpdates *updates = nullptr;
    Layer *layer;
    TimelineInputRouter *input = nullptr;
    TimelineTrackHeaderControls controls;
    TimelineTrackHeaderLayout geometry;
    QVector<TimelineTrackHeaderLayout::Slice> presentationSlices;
    TimelineTrackHeightDamage trackHeightDamage;
    QTimer resizeRefresh;
    bool resizing=false;
    double factor = 1., requestedWidth = 0., requestedOffset = 0.,requestedHeaderScale=0.;
    bool pinned = true, arranging = false, rendering = false;
    bool headerChanged=false;
};
}
