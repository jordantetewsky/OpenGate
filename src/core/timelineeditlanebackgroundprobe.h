// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include "timelineeditlanerows.h"
#include "timelinetrackheaderlayout.h"

namespace Unbound {
// A bounded trace of opaque rectangle commands from one existing Edit capture.
// Candidates are evidence for inspection and are never published as paint targets.
class TimelineEditLaneBackgroundProbe {
  public:
    bool begin(QGraphicsView *view, const QTransform &sceneFromDevice) {
        rows.clear();
        if (!view || !view->scene() || view->scene() == captured ||
            qEnvironmentVariableIntValue("OPENGATE_LANE_BACKGROUND_PROBE") != 1 ||
            view->objectName() != "m_TiTimelineView")
            return false;
        const auto layout = TimelineTrackHeaderLayout::discover(view);
        for (const auto &lane : TimelineEditLaneRows::discover(*view, layout.nativeHeaderRows)) {
            if (rows.size() >= maximumRows) break;
            rows.append({lane.sceneBounds, lane.body->objectName(), {}});
        }
        if (rows.isEmpty()) return false;
        captured = view->scene();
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
                !fill.contains(row.strip.adjusted(.5, .5, -.5, -.5)))
                continue;
            row.candidates.append(QJsonObject{{"rect", bounds(fill)}, {"color", color.name()}});
        }
    }

    void finish() {
        QJsonArray report;
        for (const auto &row : rows)
            report.append(QJsonObject{{"body", row.body}, {"strip", bounds(row.strip)},
                                      {"opaque_fill_candidates", row.candidates},
                                      {"candidate_limit_reached", row.candidates.size() == maximumCandidates}});
        if (!report.isEmpty())
            logEvent("lane-color.edit-background-probe", {{"rows", report}, {"read_only", true}});
        rows.clear();
    }

  private:
    static constexpr int maximumRows = 32;
    static constexpr int maximumCandidates = 8;
    struct Row {
        QRectF strip;
        QString body;
        QJsonArray candidates;
    };
    QPointer<QGraphicsScene> captured;
    QTransform inverse;
    QVector<Row> rows;

    static QJsonArray bounds(QRectF rect) {
        return {rect.x(), rect.y(), rect.width(), rect.height()};
    }
};
} // namespace Unbound
