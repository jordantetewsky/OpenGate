// SPDX-License-Identifier: MIT
#pragma once
#include "lanebackgroundreplay.h"
#include <QGraphicsView>
#include <QPointer>
#include <functional>
#include <utility>

namespace Unbound {
// Owns one in-memory projection of verified lane assignments on a native
// scene. Reparenting the native view doesn't create another presentation owner.
class TimelineLanePresentation : public QObject {
  public:
    using Changed = std::function<void(const QList<QRectF> &)>;

    static TimelineLanePresentation *ensure(QGraphicsView *view) {
        if (!view) return nullptr;
        if (auto found = dynamic_cast<TimelineLanePresentation *>(view->findChild<QObject *>(
                "openGateLanePresentation", Qt::FindDirectChildrenOnly)))
            return found;
        return new TimelineLanePresentation(view);
    }

    bool publish(QGraphicsScene *expected, LaneBackgroundReplay::Underlays next) {
        if (!view || !expected || view->scene() != expected) return false;
        const bool sameScene = scene == expected;
        QList<QRectF> damage;
        const int count = qMax(underlays.size(), next.size());
        for (int index = 0; index < count; ++index) {
            const auto before = index < underlays.size() ? &underlays.at(index) : nullptr;
            const auto after = index < next.size() ? &next.at(index) : nullptr;
            if (sameScene && before && after && equivalent(*before, *after)) continue;
            if (sameScene && before) appendBounds(damage, *before);
            if (after) appendBounds(damage, *after);
        }
        scene = expected;
        underlays = std::move(next);
        notify(damage);
        return true;
    }

  private:
    void notify(const QList<QRectF> &damage) {
        if (damage.isEmpty()) return;
        ++paintRevision;
        for (int i = listeners.size() - 1; i >= 0; --i)
            if (!listeners.at(i).owner) listeners.removeAt(i);
        const auto current = listeners;
        for (const auto &listener : current)
            if (listener.owner) listener.changed(damage);
    }

  public:
    LaneBackgroundReplay::Underlays current() const {
        return scene && view && view->scene() == scene ? underlays : LaneBackgroundReplay::Underlays{};
    }

    quint64 revision() const { return paintRevision; }

    // Geometry discovery elsewhere in the scene cannot invalidate the pixels
    // of a different capture. Preserve the conservative replay for any change
    // that can reach this capture, including removal and drawing order.
    static bool samePaintIn(const QRectF &area, const LaneBackgroundReplay::Underlays &before,
                            const LaneBackgroundReplay::Underlays &after) {
        if (area.isEmpty()) return false;
        const auto relevant = [&area](const auto &entry) {
            return entry.lane.opacity > 0 && entry.nativeBackground.intersected(entry.laneBounds).intersects(area);
        };
        auto left = before.cbegin(), right = after.cbegin();
        while (true) {
            while (left != before.cend() && !relevant(*left)) ++left;
            while (right != after.cend() && !relevant(*right)) ++right;
            if (left == before.cend() || right == after.cend())
                return left == before.cend() && right == after.cend();
            if (!equivalent(*left, *right)) return false;
            ++left; ++right;
        }
    }

    void setProjection(QGraphicsScene *expected, std::function<void()> next, bool reuseGeometry=false) {
        projectionScene = expected;
        project = std::move(next);
        cachedGeometry = reuseGeometry;
        geometryDirty = true;
    }
    bool hasProjection() const {
        return project && view && projectionScene && view->scene() == projectionScene;
    }
    bool refreshProjection() {
        if (!hasProjection()) return false;
        geometryDirty = false;
        project();
        return true;
    }
    bool preparePaint() {
        if(cachedGeometry && !geometryDirty)return hasProjection();
        return refreshProjection();
    }
    void invalidateGeometry() { geometryDirty = true; }

    void subscribe(QObject *owner, Changed changed) {
        if (owner && changed) listeners.append({owner, std::move(changed)});
    }

  private:
    static bool equivalent(const LaneBackgroundReplay::Underlay &left,
                           const LaneBackgroundReplay::Underlay &right) {
        const auto &a = left.lane;
        const auto &b = right.lane;
        return left.nativeBackground == right.nativeBackground && left.laneBounds == right.laneBounds &&
            left.nativeColor == right.nativeColor && a.opacity == b.opacity &&
            a.textureScale == b.textureScale && a.textureOverride == b.textureOverride &&
            a.absoluteOpacity == b.absoluteOpacity && a.swatch == b.swatch;
    }

    static void appendBounds(QList<QRectF> &damage, const LaneBackgroundReplay::Underlay &underlay) {
        if (underlay.lane.opacity <= 0) return;
        const auto changed = underlay.nativeBackground.intersected(underlay.laneBounds);
        if (!changed.isEmpty() && !damage.contains(changed)) damage.append(changed);
    }

    struct Listener {
        QPointer<QObject> owner;
        Changed changed;
    };
    explicit TimelineLanePresentation(QGraphicsView *view) : QObject(view), view(view) {
        setObjectName("openGateLanePresentation");
        view->installEventFilter(this);
        view->viewport()->installEventFilter(this);
        if (auto display = ColorDisplaySettings::shared())
            display->subscribe(this, [this](bool) {
                QList<QRectF> damage;
                for (const auto &row : current()) {
                    const auto style = row.lane.appearance();
                    if (style.texture != "flat" && style.strength > 0)
                        appendBounds(damage, row);
                }
                notify(damage);
            });
    }

    bool eventFilter(QObject *,QEvent *event) override {
        if(event->type()==QEvent::Resize || event->type()==QEvent::Show || event->type()==QEvent::LayoutRequest ||
           event->type()==QEvent::DynamicPropertyChange)invalidateGeometry();
        return false;
    }
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    LaneBackgroundReplay::Underlays underlays;
    QVector<Listener> listeners;
    quint64 paintRevision = 0;
    QPointer<QGraphicsScene> projectionScene;
    std::function<void()> project;
    bool cachedGeometry = false, geometryDirty = true;
};
} // namespace Unbound
