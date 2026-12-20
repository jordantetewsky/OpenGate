// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightpixmap.h"
#include <QHash>
#include <QPointer>
#include <QWidget>
#include <QVector>

namespace Unbound {
// GUI-thread snapshots of controls in native Fairlight row coordinates.
class MacNativeFairlightHeaderArtwork {
  public:
    using Pixmap = MacNativeFairlightPixmap::Pixmap;
    using Draw = void (*)(void *, const QRectF &, const Pixmap &, const QRectF &, bool);
    struct Row {
        QRect bounds;
        QRect controls;
        Pixmap pixmap;
        bool bus;
    };

    bool publish(QWidget *surface, QVector<Row> rows) {
        QHash<int, Row> next;
        for (auto &row : rows)
            if (row.pixmap.resource && row.bounds.contains(row.controls))
                next.insert(row.bounds.top(), std::move(row));
        bool changed = view != surface || next.size() != current.size();
        for (auto it = next.cbegin(); it != next.cend() && !changed; ++it) {
            const auto previous = current.constFind(it.key());
            changed = previous == current.cend() || previous->bounds != it->bounds ||
                previous->controls != it->controls || previous->bus != it->bus ||
                previous->pixmap.resource != it->pixmap.resource;
        }
        view = surface;
        current = std::move(next);
        return changed;
    }

    bool available(QWidget *surface) const { return view && view == surface && !current.isEmpty(); }

    const Row *at(int top, QWidget *surface) const {
        if (!available(surface)) return nullptr;
        const auto found = current.constFind(top);
        return found == current.cend() ? nullptr : &*found;
    }

    static void paint(Draw draw, void *painter, const Row &row, const QRectF &damage) {
        const QRectF area = QRectF(row.controls).intersected(damage);
        if (!area.isEmpty())
            draw(painter, area, row.pixmap, area.translated(-row.controls.topLeft()), false);
    }

  private:
    QPointer<QWidget> view;
    QHash<int, Row> current;
};
} // namespace Unbound
