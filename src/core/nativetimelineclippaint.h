// SPDX-License-Identifier: MIT
#pragma once
#include "panelcommandcontext.h"
#include "timelineclipcolorpaint.h"
#include "timelineclipcolorpreview.h"
#include "timelinelanepresentation.h"
#include "timelineproxyexposure.h"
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
        view->installEventFilter(this);
        view->viewport()->installEventFilter(this);
        for (auto bar : {view->horizontalScrollBar(), view->verticalScrollBar()})
            connect(bar, &QScrollBar::valueChanged, this, [this] { schedule(); });
        if (auto activity = NativeCommandActivity::shared())
            activityToken = activity->subscribe(this, [this](const QString &) { schedule(); });
        if (lanes) lanes->subscribe(this, [this](const QList<QRectF> &bounds) {
            if (!usesOriginalViewport(this->view)) return;
            if (!pending.isActive()) {
                fullUpdate = false;
                pending.start(0);
            }
            if (!fullUpdate) {
                for (const auto &rect : bounds)
                    laneDamage += this->view->viewportTransform().mapRect(rect).toAlignedRect();
            }
        });
        schedule();
    }
    ~NativeTimelineClipPaint() override {
        if (auto activity = NativeCommandActivity::existing()) activity->unsubscribe(activityToken);
    }
    void schedule() {
        fullUpdate = true;
        laneDamage = {};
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
    bool eventFilter(QObject *object, QEvent *event) override {
        switch (event->type()) {
        case QEvent::ParentChange:
        case QEvent::Show:
        case QEvent::Hide:
        case QEvent::Resize:
            schedule();
            break;
        case QEvent::Paint:
            if (view && object == view->viewport() && scene != view->scene()) schedule();
            break;
        default:
            break;
        }
        return false;
    }
    void paintEvent(QPaintEvent *event) override {
        if (!view || !scene || scene != view->scene()) return;
        const auto area = event->rect().intersected(rect());
        if (area.isEmpty()) return;

        const auto ratio = devicePixelRatioF();
        const QSize size(qCeil(area.width() * ratio), qCeil(area.height() * ratio));
        if (qint64(size.width()) * size.height() > 16LL * 1024 * 1024) return;
        if (replay.size() != size) replay = QImage(size, QImage::Format_ARGB32_Premultiplied);
        if (replay.isNull()) return;
        replay.setDevicePixelRatio(ratio);
        replay.fill(Qt::transparent);

        const auto viewport = view->viewportTransform();
        bool invertible = false;
        const auto sceneArea = viewport.inverted(&invertible).mapRect(QRectF(area));
        if (!invertible) return;
        laneBackground.setUnderlays(lanes ? lanes->current() : LaneBackgroundReplay::Underlays{});
        bool painted = false;
        {
            QPainter staging(&replay);
            staging.setRenderHints(view->renderHints());
            staging.setWorldTransform(viewport * QTransform::fromTranslate(-area.x(), -area.y()));
            painted = paint.render(view, &staging, [this, sceneArea](QPainter *target) {
                scene->render(target, sceneArea, sceneArea, Qt::IgnoreAspectRatio);
            }, &laneBackground, sceneArea);
        }
        if (lastReplay != painted) {
            lastReplay = painted;
            logEvent("clip-color.original.replay", {{"color_replaced", painted}});
        }
        if (painted) {
            QPainter painter(this);
            painter.drawImage(area.topLeft(), replay);
        }
    }

  private:
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    QPointer<TimelineLanePresentation> lanes;
    QMetaObject::Connection damage;
    QTimer pending;
    QRegion laneDamage;
    bool fullUpdate = true;
    TimelineClipColorPaint paint;
    QImage replay;
    TimelineProxyExposure exposure;
    std::optional<bool> lastReplay;
    LaneBackgroundReplay laneBackground;
    quint64 activityToken = 0;
    void refresh() {
        const auto damageThisFrame = std::exchange(laneDamage, {});
        const bool repaintAll = std::exchange(fullUpdate, true);
        if (!usesOriginalViewport(view) || parentWidget() != view->viewport()) {
            hide();
            exposure.reset();
            replay = {};
            lastReplay.reset();
            return;
        }
        if (scene != view->scene()) {
            disconnect(damage);
            exposure.reset();
            lastReplay.reset();
            scene = view->scene();
            damage = connect(scene, &QGraphicsScene::changed, this, [this] { schedule(); });
        }
        const auto bindings = TimelineClipColorBindings::find(view);
        QRegion affected;
        if (bindings)
            for (const auto &region : bindings->regions())
                affected += view->viewportTransform().mapRect(region.visible).toAlignedRect();
        laneBackground.setUnderlays(lanes ? lanes->current() : LaneBackgroundReplay::Underlays{});
        for (const auto &bounds : laneBackground.visibleBounds())
            affected += view->viewportTransform().mapRect(bounds).toAlignedRect();
        affected &= parentWidget()->rect();
        if (affected.isEmpty()) {
            hide();
            exposure.reset();
            replay = {};
            return;
        }
        exposure.apply(*scene);
        const bool coverageChanged = geometry() != parentWidget()->rect() || mask() != affected || isHidden();
        if (geometry() != parentWidget()->rect()) setGeometry(parentWidget()->rect());
        if (mask() != affected) setMask(affected);
        if (isHidden()) { show(); raise(); }
        update(repaintAll || coverageChanged ? affected : affected & damageThisFrame);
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
