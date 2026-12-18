// SPDX-License-Identifier: MIT
#pragma once
#include "panelcommandcontext.h"
#include "timelineclipcolorpaint.h"
#include "timelineclipcolorpreview.h"
#include "timelinelanepresentation.h"
#include "timelineproxyexposure.h"
#include "timelinesceneupdates.h"
#ifdef Q_OS_WIN
#include "timelinepainttiming.h"
#endif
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
#ifdef Q_OS_WIN
        // Windows can repaint the playhead or a nested track view without
        // emitting a scene change. Follow that native damage as well.
        updates->observeViewportPaint = true;
#else
        updates->observeViewportPaint = false;
#endif
        updates->capturing = [this] { return capturing; };
        updates->damaged = [this](const QList<QRectF> &rects) {
#ifdef Q_OS_WIN
            requestNativeDamage(rects);
#else
            Q_UNUSED(rects);
#endif
            schedule();
        };
#ifdef Q_OS_WIN
        updates->viewportDamaged = [this](const QList<QRectF> &) { schedule(); };
#endif
        updates->layoutChanged = [this] {
            updates->geometryObserved();
#ifdef Q_OS_WIN
            requestNativeDamage({});
#endif
            schedule();
        };
        updates->suspended = [this] { schedule(); };
        if (lanes) lanes->subscribe(this, [this](const QList<QRectF> &) {
            if (usesOriginalViewport(this->view)) schedule();
        });
        updates->refresh();
        schedule();
    }
    ~NativeTimelineClipPaint() override { updates->stop(); }

    void schedule() {
        if (!pending.isActive()) pending.start(0);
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
    void paintEvent(QPaintEvent *) override {
        if (!view || !scene || scene != view->scene() || replay.isNull()) return;
        QPainter painter(this);
        painter.drawImage(QPoint{}, replay);
    }

  private:
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    QPointer<TimelineLanePresentation> lanes;
    TimelineSceneUpdates *updates = nullptr;
    QTimer pending;
    TimelineClipColorPaint paint;
    QImage replay;
    TimelineProxyExposure exposure;
    LaneBackgroundReplay laneBackground;
#ifdef Q_OS_WIN
    QImage previousReplay;
    TimelinePaintTiming paintTiming{QStringLiteral("native-viewport-replay")};
#endif
    bool capturing = false;

#ifdef Q_OS_WIN
    void requestNativeDamage(const QList<QRectF> &rects) {
        if (capturing || isHidden() || !usesOriginalViewport(view)) return;
        auto native = view->viewport();
        QRegion damage;
        if (rects.isEmpty()) damage = native->rect();
        else for (const auto &rect : rects) damage += view->mapFromScene(rect).boundingRect();
        // Repaint the real, uncovered timeline wherever its scene has changed.
        // Native paint notifications themselves never re-request this damage.
        damage &= native->rect();
        damage -= mask();
        if (!damage.isEmpty()) native->update(damage);
    }
#endif
    void clearPresentation() {
        hide();
        replay = {};
#ifdef Q_OS_WIN
        previousReplay = {};
#endif
    }

    void refresh() {
        if (!usesOriginalViewport(view) || parentWidget() != view->viewport()) {
            clearPresentation();
            exposure.reset();
            return;
        }
        if (scene != view->scene()) {
            exposure.reset();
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
            exposure.reset();
            return;
        }
#ifdef Q_OS_WIN
        // Reuse the two buffers across refreshes instead of forcing a full
        // image detachment and allocation on every native paint.
        replay.swap(previousReplay);
        TimelinePaintTiming::Sample timing(paintTiming);
#endif
        if (!capture(area, viewport)) {
            clearPresentation();
            return;
        }
#ifdef Q_OS_WIN
        timing.sceneRendered();
#endif
        for (const auto &bounds : laneBackground.visibleBounds())
            affected += viewport.mapRect(bounds).toAlignedRect();
        affected &= area;
        if (affected.isEmpty()) {
            clearPresentation();
            return;
        }
#ifdef Q_OS_WIN
        const bool coverageChanged = geometry() != area || mask() != affected || isHidden();
#endif
        if (geometry() != area) setGeometry(area);
        if (mask() != affected) setMask(affected);
        if (isHidden()) { show(); raise(); }
#ifdef Q_OS_WIN
        // Repainting a child overlay can itself damage its parent viewport.
        // Do not republish identical pixels and provoke another native paint.
        if (!coverageChanged && previousReplay == replay) return;
#endif
        update(affected);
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
        if (replay.size() != size) replay = QImage(size, QImage::Format_ARGB32_Premultiplied);
        if (replay.isNull()) return false;
        replay.setDevicePixelRatio(ratio);
        replay.fill(Qt::transparent);
        bool painted = false;
        {
            QScopedValueRollback<bool> guard(capturing, true);
            exposure.apply(*scene);
            QPainter staging(&replay);
            staging.setRenderHints(view->renderHints());
            staging.setWorldTransform(viewport);
            painted = paint.renderProjected(view, &staging, [this, sceneArea](QPainter *target) {
                scene->render(target, sceneArea, sceneArea, Qt::IgnoreAspectRatio);
            }, laneBackground, lanes, sceneArea);
        }
        updates->captureFinished();
        return painted;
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
