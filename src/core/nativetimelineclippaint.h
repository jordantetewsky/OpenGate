// SPDX-License-Identifier: MIT
#pragma once
#include "panelcommandcontext.h"
#include "timelineclipcolorpaint.h"
#include "timelineclipcolorpreview.h"
#include <QPaintEvent>
#include <QScrollBar>

namespace Unbound {
// Paint only assigned clip regions above the original viewport. Resolve keeps
// its view, input, layout, scrollbars and ordinary painting outside those regions.
class NativeTimelineClipPaint : public QWidget {
  public:
    explicit NativeTimelineClipPaint(QGraphicsView *view)
        : QWidget(view->viewport()), view(view) {
        setObjectName("openGateNativeClipPaint");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setFocusPolicy(Qt::NoFocus);
        pending.setSingleShot(true);
        connect(&pending, &QTimer::timeout, this, [this] { refresh(); });
        view->installEventFilter(this);
        view->viewport()->installEventFilter(this);
        for (auto bar : {view->horizontalScrollBar(), view->verticalScrollBar()})
            connect(bar, &QScrollBar::valueChanged, this, [this] { schedule(); });
        if (auto activity = NativeCommandActivity::shared())
            activityToken = activity->subscribe(this, [this](const QString &) { schedule(); });
        schedule();
    }
    ~NativeTimelineClipPaint() override {
        if (auto activity = NativeCommandActivity::existing()) activity->unsubscribe(activityToken);
    }
    void schedule() {
        if (!pending.isActive()) pending.start(0);
    }
    static bool usesOriginalViewport(QGraphicsView *view) {
        if (!view || !view->isVisible() || !view->scene())
            return false;
        for (auto parent = view->parentWidget(); parent; parent = parent->parentWidget())
            if (parent->objectName() == "openGateTimelineContentViewport") return false;
        const auto surface = PanelCommandContext::capture(view,
            {"frameConformTimelines", "WStackPage_Audio", "frameTimelineClips",
             "frameTimelineClipsinDSM", "frameThumbnailView"});
        if (surface.panel == "frameConformTimelines")
            return view->objectName() == "m_TiTimelineView";
        if (surface.panel == "WStackPage_Audio")
            return view->inherits("UiFLTimelineView");
        if (surface.panel.isEmpty() ||
            !PanelCommandContext::capture(view, {"WStackPage_Color"}).surface)
            return false;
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
        const auto viewportTransform = view->viewportTransform();
        bool invertible = false;
        const auto viewportToScene = viewportTransform.inverted(&invertible);
        if (!invertible) return;
        const auto area = viewportToScene.mapRect(QRectF(event->rect()));
        QPainter painter(this);
        painter.fillRect(event->rect(), view->palette().brush(QPalette::Base));
        painter.setRenderHints(view->renderHints());
        painter.setWorldTransform(viewportTransform);
        paint.render(view, &painter, [this, area](QPainter *target) {
            scene->render(target, area, area, Qt::IgnoreAspectRatio);
        });
    }

  private:
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    QMetaObject::Connection damage;
    QTimer pending;
    TimelineClipColorPaint paint;
    quint64 activityToken = 0;
    void refresh() {
        if (!usesOriginalViewport(view) || parentWidget() != view->viewport()) { hide(); return; }
        if (scene != view->scene()) {
            disconnect(damage);
            scene = view->scene();
            damage = connect(scene, &QGraphicsScene::changed, this, [this] { schedule(); });
        }
        const auto bindings = TimelineClipColorBindings::find(view);
        QRegion affected;
        if (bindings)
            for (const auto &region : bindings->regions())
                affected += view->viewportTransform().mapRect(region.visible).toAlignedRect();
        affected &= parentWidget()->rect();
        if (affected.isEmpty()) { hide(); return; }
        if (geometry() != parentWidget()->rect()) setGeometry(parentWidget()->rect());
        if (mask() != affected) setMask(affected);
        if (isHidden()) { show(); raise(); }
        update(affected);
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
