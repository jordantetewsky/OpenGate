// SPDX-License-Identifier: MIT
#pragma once
#include "timelinetrackheaderlayout.h"
#include <QMouseEvent>
#include <optional>

namespace Unbound {
// Limit forced repaint to the native section whose row height actually changed.
// Native scene and viewport damage continue to be observed independently.
class TimelineTrackHeightDamage {
public:
    void beforePointer(const QMouseEvent &event, QPointF point, QGraphicsView &view,
                       const TimelineTrackHeaderLayout &layout) {
        if (event.type() == QEvent::MouseMove && event.buttons() == Qt::LeftButton &&
            event.modifiers() == Qt::NoModifier) return;
        rows.clear(); section = nullptr;
        if (event.type() != QEvent::MouseButtonPress || event.button() != Qt::LeftButton ||
            event.modifiers() != Qt::NoModifier || point.x() < 0 || point.x() >= layout.nativeWidth) return;
        for (const auto &row : layout.nativeHeaderRows) {
            if (!row.header || !row.section || point.x() < row.viewportBounds.left() ||
                point.x() > row.viewportBounds.right()) continue;
            const auto bounds = row.unclippedBounds;
            if (qAbs(point.y() - bounds.top()) > 5 && qAbs(point.y() - bounds.bottom()) > 5) continue;
            if (section && section != row.section) { rows.clear(); section = nullptr; return; }
            section = row.section;
            rows.append({row.header, row.header->sceneBoundingRect().height()});
        }
        if (!section) return;
        scene = view.scene(); transform = view.viewportTransform(); viewport = view.viewport()->rect();
        sectionBounds = section->sceneBoundingRect();
    }

    std::optional<QRectF> afterPointer(QEvent::Type type, QGraphicsView &view) {
        if (type != QEvent::MouseMove || !section || !scene || scene != view.scene() ||
            section->scene() != scene || section->sceneBoundingRect() != sectionBounds ||
            transform != view.viewportTransform() || viewport != view.viewport()->rect()) return {};
        bool resized = false;
        for (auto &row : rows) {
            if (!row.header) return {};
            const auto height = row.header->sceneBoundingRect().height();
            resized |= height != row.height;
            row.height = height;
        }
        if (!resized) return {};
        const auto visible = view.mapToScene(viewport).boundingRect();
        const auto damage = QRectF(visible.left(), sectionBounds.top(), visible.width(), sectionBounds.height()).intersected(visible);
        if (damage.isEmpty()) return {};
        return damage;
    }
private:
    struct Row { QPointer<QGraphicsObject> header; qreal height; };
    QVector<Row> rows;
    QPointer<QGraphicsProxyWidget> section;
    QPointer<QGraphicsScene> scene;
    QTransform transform;
    QRect viewport;
    QRectF sectionBounds;
};
}
