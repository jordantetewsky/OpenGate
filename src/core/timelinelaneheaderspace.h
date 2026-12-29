// SPDX-License-Identifier: MIT
#pragma once
#include "timelinetrackheaderlayout.h"
#include <QGraphicsSimpleTextItem>
#include <QGraphicsTextItem>

namespace Unbound {
// Reserve space within the pinned header after the native track buttons and
// text. The caller keeps ownership of the Lane Color controls and their actions.
class TimelineLaneHeaderSpace {
  public:
    static QRect trackBounds(const TimelineTrackHeaderLayout &layout, QGraphicsObject *header,
                             double scale) {
        if (!header || !layout.pinned || scale <= 0.) return {};
        const auto row = findRow(layout, header);
        return row ? visibleBounds(layout, *row, scale) : QRect{};
    }

    static QRect blankHeaderSpace(const TimelineTrackHeaderLayout &layout, double scale) {
        if (!layout.pinned || scale <= 0. || layout.nativeHeaderRows.isEmpty()) return {};
        double last = 0.;
        for (const auto &row : layout.nativeHeaderRows) last = qMax(last, row.viewportBounds.bottom());
        // The empty area below the last track extends across the timeline.
        // Keep the footer and every native row out of the deselection target.
        return QRectF(0., last * scale, qMax(layout.width, layout.targetSize.width()) * scale,
            qMax(0., layout.footer.top() - last) * scale).toAlignedRect();
    }

    static QRect selectionSpace(const TimelineTrackHeaderLayout &layout, QGraphicsView &root,
                                QGraphicsObject *header, double scale) {
        const auto row = findRow(layout, header);
        const auto visible = trackBounds(layout, header, scale);
        if (!row || !row->section || visible.height() < 14 || visible.width() < 28) return {};
        const auto controls = qobject_cast<QGraphicsView *>(row->section->widget());
        if (!controls) return {};

        // Audio has room between Mute and the channel format. Video and
        // subtitle rows have room after their last native icon.
        const auto name = controls->objectName();
        const bool audio = name == "AudioTrackControlsView";
        if (!audio && name != "VideoTrackControlsView" && name != "SubtitleTrackControlsView")
            return {};
        const double nativeOffset = layout.offset + layout.scrollAway / layout.ratio;
        const double scaled = layout.ratio * scale;
        const auto targetFor = [&](int nativeLeft, int nativeWidth) {
            const int left = qCeil((nativeLeft - nativeOffset) * scaled);
            const int right = qFloor((nativeLeft + nativeWidth - nativeOffset) * scaled);
            return QRect(left, visible.top() + 2, right - left, qMin(22, visible.height() - 3));
        };
        const QVector<QRect> candidates = audio
            ? QVector<QRect>{targetFor(198, 23), targetFor(201, 13)}
            : QVector<QRect>{targetFor(173, 24), targetFor(177, 14)};
        for (const auto &target : candidates) {
            if (target.width() < 8 || target.height() < 10 || !visible.contains(target)) continue;
            const auto nativeStart = layout.toNative(QPointF(target.topLeft()) / scale);
            const auto nativeEnd = layout.toNative(QPointF(target.bottomRight()) / scale);
            const auto start = row->section->mapFromScene(root.mapToScene(nativeStart.toPoint()));
            const auto end = row->section->mapFromScene(root.mapToScene(nativeEnd.toPoint()));
            const auto local = QRectF(start, end).normalized().translated(-controls->viewport()->pos());
            bool free = true;
            for (auto item : controls->items(local.toAlignedRect(), Qt::IntersectsItemShape)) {
                if (!header->isAncestorOf(item)) continue;
                const auto object = item->toGraphicsObject();
                if (object && object->inherits("UiTiTrackLayerItem") &&
                    item->boundingRect().width() >= header->boundingRect().width() - 4.) continue;
                if (qgraphicsitem_cast<QGraphicsTextItem *>(item) ||
                    qgraphicsitem_cast<QGraphicsSimpleTextItem *>(item) ||
                    item->acceptedMouseButtons().testFlag(Qt::LeftButton)) {
                    free = false;
                    break;
                }
            }
            if (free) return target;
        }
        return {};
    }

    static QRect available(const TimelineTrackHeaderLayout &layout, QGraphicsObject *header,
                           double scale, QSize size) {
        if (!header || !layout.pinned || scale <= 0.) return {};
        const auto row = findRow(layout, header);
        if (!row) return {};
        const auto visible = visibleBounds(layout, *row, scale);
        const auto reserve = nativeContentBottom(*header) * layout.ratio;
        const auto headerTop = row->unclippedBounds.contains(row->viewportBounds)
            ? row->unclippedBounds.top() : row->viewportBounds.top();
        const auto top = qMax(visible.top(), qCeil((headerTop + reserve) * scale));
        const auto available = QRect(QPoint(visible.left(), top), visible.bottomRight())
            .adjusted(8, 4, -8, -4);
        return available.width() >= size.width() && available.height() >= size.height()
            ? available : QRect{};
    }

  private:
    static const TimelineNativeTrackRows::Row *findRow(const TimelineTrackHeaderLayout &layout,
                                                        QGraphicsObject *header) {
        for (const auto &row : layout.nativeHeaderRows)
            if (row.header == header) return &row;
        return nullptr;
    }

    static QRect visibleBounds(const TimelineTrackHeaderLayout &layout,
                               const TimelineNativeTrackRows::Row &row, double scale) {
        const auto top = qMax(0., row.viewportBounds.top());
        const auto bottom = qMin(row.viewportBounds.bottom(), layout.footer.top());
        return QRectF(0., top * scale, layout.width * scale,
                      qMax(0., bottom - top) * scale).toAlignedRect();
    }

    static double nativeContentBottom(QGraphicsObject &header) {
        double bottom = 54.;
        for (auto item : header.childItems()) {
            if (!item->isVisible()) continue;
            const auto object = item->toGraphicsObject();
            if (qgraphicsitem_cast<QGraphicsTextItem *>(item) ||
                qgraphicsitem_cast<QGraphicsSimpleTextItem *>(item) ||
                (object && (object->inherits("UiTiTrackNameEditItem") || object->inherits("UiTiTrackLayerItem"))))
                bottom = qMax(bottom, item->mapRectToParent(item->boundingRect()).bottom());
        }
        return bottom;
    }
};
} // namespace Unbound
