// SPDX-License-Identifier: MIT
#pragma once
#include "lanetrackselection.h"
#include <QGraphicsScene>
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
        // Qt reports Command as ControlModifier on macOS.
        selection.click(key, modifiers.testFlag(Qt::ControlModifier),
                        modifiers.testFlag(Qt::ShiftModifier));
    }

    LaneTrackSelection context(const QString &key) {
        if (!scene || !selection.contextClick(key)) return {};
        return selection;
    }

  private:
    QPointer<QGraphicsScene> scene;
    LaneTrackSelection selection;
};
} // namespace Unbound
