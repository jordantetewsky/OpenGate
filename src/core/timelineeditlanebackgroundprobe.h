// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include "timelineeditlanerows.h"
#include "timelinetrackheaderlayout.h"

namespace Unbound {
// A bounded trace of opaque rectangle commands from existing Edit captures.
// Candidates are evidence for inspection and are never published as paint targets.
class TimelineEditLaneBackgroundProbe {
  public:
    bool begin(QGraphicsView *view, const QRectF &area, const QTransform &sceneFromDevice) {
        static const bool enabled = qEnvironmentVariableIntValue("OPENGATE_LANE_BACKGROUND_PROBE") == 1;
        rows.clear();
        if (!enabled || !view || !view->scene() || area.isEmpty() ||
            view->objectName() != "m_TiTimelineView")
            return false;
        if (captured != view->scene()) {
            captured = view->scene();
            reported.clear();
        }
        if (reported.size() >= maximumRows) return false;

        const auto layout = TimelineTrackHeaderLayout::discover(view);
        for (const auto &lane : TimelineEditLaneRows::discover(*view, layout.nativeHeaderRows)) {
            if (reported.size() >= maximumRows) break;
            const auto exposed = lane.sceneBounds.intersected(area);
            if (exposed.width() < 2.0 || exposed.height() < 2.0 || reported.contains(lane.header))
                continue;
            reported.append(lane.header);
            rows.append({lane.sceneBounds, exposed, lane.body->objectName(), {}});
        }
        if (rows.isEmpty()) return false;
        inverse = sceneFromDevice;
        return true;
    }

    void observe(QPainter &painter, const QRectF &rect, QColor color, const QTransform &device) {
        if (color.alpha() != 255 || painter.opacity() != 1.0 ||
            painter.compositionMode() != QPainter::CompositionMode_SourceOver)
            return;
        const auto transform = device * inverse;
        if (transform.type() > QTransform::TxScale) return;
        const auto fill = transform.mapRect(rect);
        for (auto &row : rows) {
            if (row.candidates.size() >= maximumCandidates ||
                !fill.contains(row.exposed.adjusted(.5, .5, -.5, -.5)))
                continue;
            row.candidates.append(QJsonObject{{"rect", bounds(fill)}, {"color", color.name()}});
        }
    }

    void finish() {
        QJsonArray report;
        for (const auto &row : rows)
            report.append(QJsonObject{{"body", row.body}, {"strip", bounds(row.strip)},
                                      {"exposed", bounds(row.exposed)}, {"opaque_fill_candidates", row.candidates},
                                      {"candidate_limit_reached", row.candidates.size() == maximumCandidates}});
        if (!report.isEmpty())
            logEvent("lane-color.edit-background-probe", {{"rows", report}, {"read_only", true}});
        rows.clear();
    }

  private:
    static constexpr int maximumRows = 32;
    static constexpr int maximumCandidates = 8;
    struct Row {
        QRectF strip, exposed;
        QString body;
        QJsonArray candidates;
    };
    QPointer<QGraphicsScene> captured;
    QVector<QPointer<QGraphicsObject>> reported;
    QTransform inverse;
    QVector<Row> rows;

    static QJsonArray bounds(QRectF rect) {
        return {rect.x(), rect.y(), rect.width(), rect.height()};
    }
};
} // namespace Unbound
