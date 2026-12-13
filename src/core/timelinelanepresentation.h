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
    static TimelineLanePresentation *ensure(QGraphicsView *view) {
        if (!view) return nullptr;
        if (auto found = dynamic_cast<TimelineLanePresentation *>(view->findChild<QObject *>(
                "openGateLanePresentation", Qt::FindDirectChildrenOnly)))
            return found;
        return new TimelineLanePresentation(view);
    }

    bool publish(QGraphicsScene *expected, LaneBackgroundReplay::Underlays next) {
        if (!view || !expected || view->scene() != expected) return false;
        scene = expected;
        underlays = std::move(next);
        for (int i = listeners.size() - 1; i >= 0; --i)
            if (!listeners.at(i).owner) listeners.removeAt(i);
        const auto current = listeners;
        for (const auto &listener : current)
            if (listener.owner) listener.changed();
        return true;
    }

    LaneBackgroundReplay::Underlays current() const {
        return scene && view && view->scene() == scene ? underlays : LaneBackgroundReplay::Underlays{};
    }

    void subscribe(QObject *owner, std::function<void()> changed) {
        if (owner && changed) listeners.append({owner, std::move(changed)});
    }

  private:
    struct Listener {
        QPointer<QObject> owner;
        std::function<void()> changed;
    };
    explicit TimelineLanePresentation(QGraphicsView *view) : QObject(view), view(view) {
        setObjectName("openGateLanePresentation");
    }

    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    LaneBackgroundReplay::Underlays underlays;
    QVector<Listener> listeners;
};
} // namespace Unbound
