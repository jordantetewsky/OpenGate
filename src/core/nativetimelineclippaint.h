// SPDX-License-Identifier: MIT
#pragma once
#include "panelcommandcontext.h"
#include "timelineclipcolorpaint.h"
#include "timelineclipcolorpreview.h"
#include "timelinelanepresentation.h"
#include "timelinesceneupdates.h"
#include "timelinescenerenderer.h"
#include <QScopedValueRollback>
#include <QPaintEvent>
#include <QScrollBar>

namespace Unbound {
// Paint only assigned clip regions above the original viewport. Resolve keeps
// its view, input, layout, scrollbars and ordinary painting outside those regions.
class NativeTimelineClipPaint : public QWidget {
  public:
    explicit NativeTimelineClipPaint(QGraphicsView *view)
        : QWidget(view->viewport()), view(view), lanes(TimelineLanePresentation::ensure(view)) {
        setObjectName("openGateNativeClipPaint");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        pending.setSingleShot(true);
        connect(&pending, &QTimer::timeout, this, [this] { refresh(); });
        updates = new TimelineSceneUpdates(view, this);
        updates->observeViewportPaint = false;
        updates->observeNativeCursor = true;
        updates->trackGeometryChanged = [this]{if(lanes)lanes->invalidateGeometry();};
        updates->capturing = [this] { return capturing; };
        updates->damaged = [this](const QList<QRectF> &damage) {
            if (damage.isEmpty()) {
                renderer.invalidateAll();
                dirty = {};
            } else for (const auto &area : damage) {
                renderer.invalidate(area);
                if (this->view)
                    dirty += this->view->viewportTransform().mapRect(TimelineSceneRenderer::damageBounds(area)).toAlignedRect();
            }
            schedule();
        };
        updates->layoutChanged = [this] {
            if(lanes)lanes->invalidateGeometry();
            updates->geometryObserved();
            renderer.invalidateAll();
            schedule();
        };
        updates->suspended = [this] { schedule(); };
        if(auto bindings=TimelineClipColorBindings::find(view))bindings->subscribe(this,[this](const QList<QRectF> &){
            if(usesOriginalViewport(this->view))updates->commandCompleted();
        });
        if (lanes) lanes->subscribe(this, [this](const QList<QRectF> &damage) {
            if (usesOriginalViewport(this->view) && updates->damaged) updates->damaged(damage);
        });
        updates->refresh();
        schedule();
    }
    ~NativeTimelineClipPaint() override { updates->stop(); }

    void schedule() {
        if (!pending.isActive()) pending.start(0);
    }

    // Native jog can move the playhead without emitting scene damage. Keep
    // its painted regions in sync with the viewport on the next GUI turn.
    static void motionDelivered(QGraphicsView *view) {
        if (!usesOriginalViewport(view)) return;
        auto *overlay = view->viewport()->findChild<QWidget *>(
            "openGateNativeClipPaint", Qt::FindDirectChildrenOnly);
        auto *paint = dynamic_cast<NativeTimelineClipPaint *>(overlay);
        if (paint && paint->isVisible()) paint->updates->commandCompleted();
    }

    static bool usesOriginalViewport(QGraphicsView *view) {
        if (!view || !view->isVisible() || view->objectName() != "m_TiTimelineView" ||
            !view->scene() || !PanelCommandContext::capture(view, {"frameConformTimelines"}).surface)
            return false;
        for (auto parent = view->parentWidget(); parent; parent = parent->parentWidget())
            if (parent->objectName() == "openGateTimelineContentViewport") return false;
        return true;
    }

  protected:
    void paintEvent(QPaintEvent *event) override {
        if (!view || !scene || scene != view->scene() || source.isEmpty()) return;
        QPainter painter(this);
        renderer.draw(painter, QRectF(QPointF(), source.size()), rect(),event->region());
    }

  private:
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    QPointer<TimelineLanePresentation> lanes;
    TimelineSceneUpdates *updates = nullptr;
    QTimer pending;
    TimelineClipColorPaint paint;
    TimelineSceneRenderer renderer;
    QRectF source;
    QRegion dirty;
    LaneBackgroundReplay laneBackground;
    bool capturing = false;

    void clearPresentation() {
        hide();
        source = {};
        dirty = {};
        renderer.reset();
    }

    void refresh() {
        if (!usesOriginalViewport(view) || parentWidget() != view->viewport()) {
            clearPresentation();
            return;
        }
        if (scene != view->scene()) {
            scene = view->scene();
            updates->refresh();
        }

        const bool hasProjection = lanes && lanes->hasProjection();
        const auto viewport = view->viewportTransform();
        QRegion affected;
        if (const auto bindings = TimelineClipColorBindings::find(view))
            for (const auto &region : bindings->regions())
                affected += viewport.mapRect(region.visible).toAlignedRect();
        const auto area = parentWidget()->rect();
        if (affected.isEmpty() && !hasProjection && (!lanes || lanes->current().isEmpty())) {
            clearPresentation();
            return;
        }
        const auto damage = std::exchange(dirty, QRegion{});
        const bool partial = !renderer.fullDamage() && !damage.isEmpty() &&
                             source == viewport.inverted().mapRect(QRectF(area));
        if (!capture(area, viewport)) {
            clearPresentation();
            return;
        }
        for (const auto &bounds : laneBackground.visibleBounds())
            affected += viewport.mapRect(bounds).toAlignedRect();
        affected &= area;
        if (affected.isEmpty()) {
            clearPresentation();
            return;
        }
        if (geometry() != area) setGeometry(area);
        const bool changed = mask() != affected;
        if (changed) setMask(affected);
        if (isHidden()) { show(); raise(); }
        update(partial && !changed ? affected.intersected(damage) : affected);
    }

    bool capture(const QRect &area, const QTransform &viewport) {
        // Qt can paint embedded track views in separate damage rectangles
        // while they scroll. Replay one viewport snapshot so the mask, lane
        // fills and native controls all use the same scroll coordinates.
        const auto ratio = devicePixelRatioF();
        const QSize size(qCeil(area.width() * ratio), qCeil(area.height() * ratio));
        if (size.isEmpty() || qint64(size.width()) * size.height() > 16LL * 1024 * 1024) return false;
        bool invertible = false;
        const auto sceneArea = viewport.inverted(&invertible).mapRect(QRectF(area));
        if (!invertible) return false;
        // Keep the same pixel phase as the managed timeline. Partial captures
        // must preserve the previously painted clip and lane backgrounds.
        bool painted = !renderer.fullDamage() && !source.isEmpty() && source == sceneArea;
        renderer.paintNative = [this, &painted](QPainter *target,
                const std::function<void(QPainter *)> &draw, const QRectF &bounds) {
            target->setRenderHints(view->renderHints());
            painted |= paint.renderProjected(view, target, draw, laneBackground, lanes, bounds);
        };
        bool rendered;
        {
            QScopedValueRollback<bool> guard(capturing, true);
            rendered = renderer.render(scene, sceneArea, ratio, {});
        }
        renderer.paintNative = {};
        updates->captureFinished();
        source = sceneArea;
        return rendered && painted;
    }
};

// Attach restoration on the first real native viewport event, including when a
// reopened project creates its view while Original Resolve UI is already active.
class NativeTimelineClipPaintDiscovery : public QObject {
  public:
    explicit NativeTimelineClipPaintDiscovery(QObject *owner) : QObject(owner) {
        qApp->installEventFilter(this);
    }
  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() != QEvent::Paint && event->type() != QEvent::Show) return false;
        const auto widget = qobject_cast<QWidget *>(object);
        if (!widget) return false;
        auto view = qobject_cast<QGraphicsView *>(widget);
        if (!view) view = qobject_cast<QGraphicsView *>(widget->parentWidget());
        if (!NativeTimelineClipPaint::usesOriginalViewport(view) ||
            view->viewport()->findChild<QWidget *>("openGateNativeClipPaint", Qt::FindDirectChildrenOnly))
            return false;
        if (!platformClipColorAssignmentBackend()) return false;
        const auto adapter = TimelineClipColorPreview::ensure(view);
        if (adapter && adapter->persistent()) new NativeTimelineClipPaint(view);
        return false;
    }
};
} // namespace Unbound
