// SPDX-License-Identifier: MIT
#pragma once
#include "panelancestry.h"
#include "timelinetrackheaderlayout.h"
#include <algorithm>
#include <optional>

namespace Unbound {
// Match each live Edit header to its visible body strip. This supplies
// geometry only. The document adapter supplies track identity and paint proof.
class TimelineEditLaneRows {
  public:
    struct Lane {
        QPointer<QGraphicsObject> header;
        QPointer<QGraphicsView> body;
        QRectF sceneBounds;
    };

    struct Hit {
        QPointer<QGraphicsView> view;
        Lane lane;
    };

    static QGraphicsView *controlsFor(QGraphicsScene *scene, const TimelineNativeTrackRows::Row &row) {
        if (!scene || !row.header || !row.section || row.section->scene() != scene) return nullptr;
        const auto controls = qobject_cast<QGraphicsView *>(row.section->widget());
        return controls && controls->scene() && row.header->scene() == controls->scene()
            ? controls : nullptr;
    }

    static std::optional<Hit> hit(QWidget &origin, QPoint global) {
        QSet<QWidget *> visited;
        for (auto widget = &origin; widget && !visited.contains(widget); widget = panelParent(widget)) {
            visited.insert(widget);
            if (widget->objectName() != "m_TiTimelineView") continue;
            const auto view = qobject_cast<QGraphicsView *>(widget);
            if (!view || !view->isVisible()) return {};
            const auto layout = TimelineTrackHeaderLayout::discover(view);
            const auto point = view->viewport()->mapFromGlobal(global);
            const auto header = TimelineNativeTrackRows::hit(layout.nativeHeaderRows, point);
            if (!header) return {};
            for (const auto &lane : discover(*view, layout.nativeHeaderRows))
                if (lane.header == header) return Hit{view, lane};
            return {};
        }
        return {};
    }

    static QVector<TimelineNativeTrackRows::Row> trackOrder(QGraphicsView &root) {
        QVector<TimelineNativeTrackRows::Row> rows;
        if (!root.scene()) return rows;
        for (auto item : root.scene()->items()) {
            auto section = qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
            auto controls = section ? qobject_cast<QGraphicsView *>(section->widget()) : nullptr;
            if (!controls || !controls->objectName().endsWith("TrackControlsView")) continue;
            const auto bounds = root.viewportTransform().mapRect(section->sceneBoundingRect());
            if (qAbs(bounds.left()) > 2 || bounds.width() < 40) continue;
            auto next = TimelineNativeTrackRows::inSection(root, *section, *controls, bounds, false);
            rows += next;
        }
        std::stable_sort(rows.begin(), rows.end(), [](const auto &left, const auto &right) {
            const auto leftSection = left.section->sceneBoundingRect().top();
            const auto rightSection = right.section->sceneBoundingRect().top();
            return leftSection == rightSection ? left.viewportBounds.top() < right.viewportBounds.top()
                                               : leftSection < rightSection;
        });
        return rows;
    }

    static QVector<Lane> discover(QGraphicsView &root, const QVector<TimelineNativeTrackRows::Row> &rows) {
        QVector<Lane> lanes;
        auto scene = root.scene();
        if (!scene || rows.isEmpty()) return lanes;
        const auto rootToViewport = root.viewportTransform();
        bool invertible = false;
        const auto viewportToRoot = rootToViewport.inverted(&invertible);
        if (!invertible) return lanes;

        QVector<Section> bodies;
        for (auto item : scene->items()) {
            auto proxy = qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
            auto view = proxy ? qobject_cast<QGraphicsView *>(proxy->widget()) : nullptr;
            if (!view || !view->scene() || !proxy->isVisible()) continue;
            const auto name = view->objectName();
            if (name != "VideoTracksView" && name != "AudioTracksView" && name != "SubtitleTracksView")
                continue;
            const auto bodyViewport = QRectF(view->viewport()->geometry());
            const auto bounds = rootToViewport.mapRect(proxy->mapRectToScene(bodyViewport));
            if (!bounds.isEmpty())
                bodies.append({view, name, rootToViewport.mapRect(proxy->sceneBoundingRect()), bounds});
        }
        for (const auto &row : rows) {
            const auto controls = controlsFor(scene, row);
            if (!controls) continue;
            const auto name = controls->objectName();
            if (!name.endsWith("TrackControlsView")) continue;
            const QString expected = name.chopped(QStringLiteral("TrackControlsView").size()) + "TracksView";
            const auto headerSection = rootToViewport.mapRect(row.section->sceneBoundingRect());
            const auto body = match(bodies, expected, headerSection);
            if (!body) continue;
            const QRectF strip(body->bounds.left(), row.viewportBounds.top(),
                               body->bounds.width(), row.viewportBounds.height());
            const auto visible = strip.intersected(body->bounds).intersected(root.viewport()->rect());
            if (!visible.isEmpty())
                lanes.append({row.header, body->view, viewportToRoot.mapRect(visible)});
        }
        return lanes;
    }

  private:
    struct Section {
        QGraphicsView *view;
        QString name;
        QRectF frame, bounds;
    };

    static const Section *match(const QVector<Section> &bodies, const QString &name,
                                const QRectF &header) {
        const Section *matched = nullptr;
        for (const auto &body : bodies) {
            if (body.name != name || qAbs(body.frame.top() - header.top()) > 1.0 ||
                qAbs(body.frame.left() - header.right()) > 1.0)
                continue;
            if (matched) return nullptr;
            matched = &body;
        }
        return matched;
    }
};
} // namespace Unbound
