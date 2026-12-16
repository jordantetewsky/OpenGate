// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include "timelineeditlanerows.h"
#include "timelinetrackheaderlayout.h"
#include <algorithm>

namespace Unbound {
// A bounded trace of opaque rectangle commands from existing Edit captures.
// Candidates are evidence for inspection and are never published as paint targets.
class TimelineEditLaneBackgroundProbe {
  public:
    bool begin(QGraphicsView *view, const QRectF &area, const QTransform &sceneFromDevice) {
        static const bool enabled = qEnvironmentVariableIntValue("OPENGATE_LANE_BACKGROUND_PROBE") == 1;
        rows.clear();
        if (!view || (!enabled && !view->property("openGateLaneProbeEnabled").toBool()) ||
            !view->scene() || area.isEmpty() ||
            view->objectName() != "m_TiTimelineView")
            return false;
        if (captured != view->scene()) {
            captured = view->scene();
            reported.clear();
            captures = 0;
        }
        root = view;
        reported.erase(std::remove_if(reported.begin(), reported.end(),
            [](const Sample &sample) { return sample.header.isNull(); }), reported.end());

        const auto layout = TimelineTrackHeaderLayout::discover(view);
        for (const auto &lane : TimelineEditLaneRows::discover(*view, layout.nativeHeaderRows)) {
            if (rows.size() >= maximumRowsPerCapture) break;
            const auto exposed = lane.sceneBounds.intersected(area);
            if (exposed.width() < 2.0 || exposed.height() < 2.0) continue;
            const auto previous = std::find_if(reported.begin(), reported.end(), [&](const Sample &sample) {
                return sample.header == lane.header;
            });
            if (previous != reported.end()) {
                if (previous->strip == lane.sceneBounds &&
                    previous->exposed.width() >= exposed.width() &&
                    previous->exposed.height() >= exposed.height())
                    continue;
                *previous = {lane.header, lane.sceneBounds, exposed};
            } else {
                reported.append({lane.header, lane.sceneBounds, exposed});
            }
            rows.append({lane.sceneBounds, exposed, lane.body->objectName(), lane.header, {}});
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
        auto stored = root ? root->property(evidenceProperty).toJsonObject() : QJsonObject{};
        if (stored["scene"] != sceneKey(captured)) stored = {{"scene", sceneKey(captured)}};
        for (const auto &row : rows) {
            const QJsonObject entry{{"body", row.body}, {"strip", bounds(row.strip)},
                {"exposed", bounds(row.exposed)}, {"opaque_fill_candidates", row.candidates},
                {"candidate_limit_reached", row.candidates.size() == maximumCandidates}};
            if (row.header) stored[objectKey(row.header)] = entry;
            report.append(entry);
        }
        if (!report.isEmpty() && root && captured && root->scene() == captured) {
            QSet<QString> liveKeys;
            liveKeys.insert("scene");
            for (const auto &sample : reported)
                if (sample.header) liveKeys.insert(objectKey(sample.header));
            for (const auto &key : stored.keys())
                if (!liveKeys.contains(key)) stored.remove(key);
            if (stored != root->property(evidenceProperty).toJsonObject())
                root->setProperty(evidenceProperty, stored);
            if (captures < maximumLoggedCaptures) {
                ++captures;
                logEvent("lane-color.edit-background-probe", {{"rows", report}, {"read_only", true}});
            }
        }
        rows.clear();
    }

    static QJsonObject evidence(QGraphicsView &view, QGraphicsObject &header) {
        const auto stored = view.property(evidenceProperty).toJsonObject();
        return stored["scene"] == sceneKey(view.scene()) ? stored[objectKey(&header)].toObject()
                                                        : QJsonObject{};
    }

  private:
    static constexpr const char *evidenceProperty = "openGateLaneBackgroundEvidence";
    static constexpr int maximumRowsPerCapture = 64;
    static constexpr int maximumLoggedCaptures = 64;
    static constexpr int maximumCandidates = 8;
    struct Row {
        QRectF strip, exposed;
        QString body;
        QPointer<QGraphicsObject> header;
        QJsonArray candidates;
    };
    struct Sample {
        QPointer<QGraphicsObject> header;
        QRectF strip, exposed;
    };
    QPointer<QGraphicsView> root;
    QPointer<QGraphicsScene> captured;
    QVector<Sample> reported;
    int captures = 0;
    QTransform inverse;
    QVector<Row> rows;

    static QString objectKey(const QObject *object) { return QString::number(quintptr(object), 16); }
    static QString sceneKey(const QGraphicsScene *scene) { return objectKey(scene); }
    static QJsonArray bounds(QRectF rect) {
        return {rect.x(), rect.y(), rect.width(), rect.height()};
    }
};
} // namespace Unbound
