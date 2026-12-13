// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsObject>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QPointer>

namespace Unbound {
// Native Edit header row geometry and runtime hit testing. Graphics objects
// identify a live header only. They are never written into project metadata.
class TimelineNativeTrackRows {
  public:
    struct Row {
        QPointer<QGraphicsObject> header;
        QRectF viewportBounds;
        QPointer<QGraphicsProxyWidget> section;
    };

    static QVector<Row> inSection(QGraphicsView &root, QGraphicsProxyWidget &proxy,
                                  QGraphicsView &controls, const QRectF &sectionBounds) {
        QVector<Row> rows;
        if (!controls.scene()) return rows;
        for (auto item : controls.scene()->items()) {
            auto header = item->toGraphicsObject();
            if (!header || !header->isVisible() || !header->inherits("UiTiTrackControlItem"))
                continue;
            auto local = controls.viewportTransform().mapRect(header->sceneBoundingRect());
            local.translate(controls.viewport()->pos());
            const auto row = root.viewportTransform().mapRect(proxy.mapRectToScene(local))
                                 .intersected(sectionBounds);
            if (!row.isEmpty()) rows.append({header, row, &proxy});
        }
        return rows;
    }

    static QPointer<QGraphicsObject> hit(const QVector<Row> &rows, const QPointF &point) {
        QPointer<QGraphicsObject> result;
        for (const auto &row : rows) {
            if (!row.header || !row.viewportBounds.contains(point)) continue;
            if (result && result != row.header) return {};
            result = row.header;
        }
        return result;
    }
};
} // namespace Unbound
