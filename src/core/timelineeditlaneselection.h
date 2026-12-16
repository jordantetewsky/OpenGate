// SPDX-License-Identifier: MIT
#pragma once
#include "lanetrackselection.h"
#include <QGraphicsScene>
#include <QCoreApplication>
#include <QPointer>

namespace Unbound {
// Lane selection for one Edit view. This observes track header input and
// never consumes Resolve's clip, track, text, or menu events.
class TimelineEditLaneSelection {
  public:
    void sync(QGraphicsScene *next, QStringList order) {
        if (scene != next) {
            selection.clear();
            scene = next;
        }
        selection.setTrackOrder(std::move(order));
    }

    void press(const QString &key, Qt::KeyboardModifiers modifiers) {
        auto toggle = Qt::ControlModifier;
#ifdef Q_OS_MAC
        if (QCoreApplication::testAttribute(Qt::AA_MacDontSwapCtrlAndMeta))
            toggle = Qt::MetaModifier;
#endif
        const bool toggling = modifiers.testFlag(toggle);
        const bool extending = modifiers.testFlag(Qt::ShiftModifier);
        if (!toggling && !extending && selection.onlyContains(key))
            selection.clear();
        else
            selection.click(key, toggling, extending);
    }

    void clear() { selection.clear(); }
    QStringList keys() const { return selection.keys(); }
    QStringList order() const { return selection.order(); }
    void replace(const QStringList &keys, const QString &current) {
        if (scene) selection.replace(keys, current);
    }

    bool hasSelection() const { return scene && !selection.keys().isEmpty(); }

    bool selected(const QString &key) const {
        return scene && selection.contains(key);
    }

    LaneTrackSelection context(const QString &key) const {
        if (!scene) return {};
        auto target = selection;
        return target.contextClick(key) ? target : LaneTrackSelection{};
    }

  private:
    QPointer<QGraphicsScene> scene;
    LaneTrackSelection selection;
};
} // namespace Unbound
