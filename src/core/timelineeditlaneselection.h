// SPDX-License-Identifier: MIT
#pragma once
#include "lanetrackselection.h"
#include "timelinelaneselectionbutton.h"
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
            clear();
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

    void beginSweep(const QString &key) {
        endSweep();
        if (!scene || !selection.order().contains(key)) return;
        sweepAnchor = key;
        const auto keys = selection.keys();
        sweepOriginal = QSet<QString>(keys.cbegin(), keys.cend());
        sweepSelects = !sweepOriginal.contains(key);
    }

    bool sweepTo(const QString &key) {
        if (sweepAnchor.isEmpty() || sweepEnd == key) return false;
        const auto tracks = selection.order();
        const int first = tracks.indexOf(sweepAnchor), last = tracks.indexOf(key);
        if (first < 0 || last < 0) return false;
        auto keys = sweepOriginal;
        for (int i = qMin(first, last); i <= qMax(first, last); ++i) {
            if (sweepSelects) keys.insert(tracks.at(i));
            else keys.remove(tracks.at(i));
        }
        selection.replace(keys.values(), sweepAnchor);
        sweepEnd = key;
        return true;
    }

    void endSweep() {
        sweepAnchor.clear();
        sweepEnd.clear();
        sweepOriginal.clear();
    }

    // Both Edit coordinators present the same selector widgets. Use their
    // vertical positions so sideways drift stays in the original control.
    template<class Headers>
    void previewSweep(QPoint global, const Headers &headers) {
        for (auto it = headers.cbegin(); it != headers.cend(); ++it) {
            const auto button = it->selector;
            if (!button || !button->isVisible()) continue;
            const int y = button->mapFromGlobal(global).y();
            if (y < 0 || y >= button->height()) continue;
            if (sweepTo(it.key())) {
                for (auto header = headers.cbegin(); header != headers.cend(); ++header)
                    if (header->selector)
                        header->selector->setChecked(selected(header.key()));
            }
            break;
        }
    }

    void clear() {
        endSweep();
        selection.clear();
    }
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
    QSet<QString> sweepOriginal;
    QString sweepAnchor, sweepEnd;
    bool sweepSelects = false;
};
} // namespace Unbound
