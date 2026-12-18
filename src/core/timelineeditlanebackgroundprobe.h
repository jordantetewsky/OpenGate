// SPDX-License-Identifier: MIT
#pragma once
#include "diagnostics.h"
#include "timelineeditlanefill.h"
#include "timelineeditlanerows.h"
#include "timelinetrackheaderlayout.h"
#include <algorithm>

namespace Unbound {
// A bounded trace of opaque lane and header fills from existing Edit captures.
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
            sample(lane.sceneBounds, area, lane.body->objectName(), lane.header, false, lane.body);
        }
        bool invertible = false;
        const auto sceneFromViewport = view->viewportTransform().inverted(&invertible);
        if (invertible) {
            for (const auto &row : layout.nativeHeaderRows)
                sample(sceneFromViewport.mapRect(row.viewportBounds), area,
                       QStringLiteral("UiTiTrackControlItem"), row.header, true,
                       row.section ? qobject_cast<QGraphicsView *>(row.section->widget()) : nullptr,
                       sceneFromViewport.mapRect(row.unclippedBounds));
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
            const auto interior = row.exposed.adjusted(.5, .5, -.5, -.5);
            const auto side = row.strip.intersected(fill);
            const bool headerGutter = row.trackHeader && side.width() >= 2 && side.width() <= 16 &&
                side.left() - row.strip.left() <= 8 && side.top() <= interior.top() + 1 &&
                side.bottom() >= interior.bottom() - 1 &&
                TimelineEditLaneFill::matches(color, TimelineEditLaneFill::Surface::Header);
            if (row.candidates.size() >= maximumCandidates ||
                (!fill.contains(interior) && !headerGutter)) continue;
            row.candidates.append(QJsonObject{{"rect", bounds(fill)}, {"color", color.name()}});
        }
    }

    void finish() {
        QJsonArray report;
        auto stored = root ? root->property(evidenceProperty).toJsonObject() : QJsonObject{};
        if (stored["scene"] != sceneKey(captured)) stored = {{"scene", sceneKey(captured)}};
        for (const auto &row : rows) {
            const QJsonObject entry{{"body", row.body}, {"strip", bounds(row.strip)},
                {"exposed", bounds(row.exposed)}, {"native_strip", bounds(row.nativeStrip)},
                {"opaque_fill_candidates", row.candidates},
                {"candidate_limit_reached", row.candidates.size() == maximumCandidates}};
            if (row.header && !row.candidates.isEmpty()) {
                auto evidence = entry;
                if (row.section) evidence["section"] = objectKey(row.section);
                stored[objectKey(row.header, row.trackHeader)] = evidence;
                remember(row);
            }
            report.append(entry);
        }
        if (!report.isEmpty() && root && captured && root->scene() == captured) {
            QSet<QString> liveKeys;
            liveKeys.insert("scene");
            for (const auto &sample : reported)
                if (sample.header) liveKeys.insert(objectKey(sample.header, sample.trackHeader));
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

    static QJsonObject evidence(QGraphicsView &view, QGraphicsObject &header, bool trackHeader = false) {
        const auto stored = view.property(evidenceProperty).toJsonObject();
        return stored["scene"] == sceneKey(view.scene()) ? stored[objectKey(&header, trackHeader)].toObject()
                                                        : QJsonObject{};
    }

    static QJsonArray sectionCandidates(QGraphicsView &view, const QGraphicsView &body) {
        const auto stored = view.property(evidenceProperty).toJsonObject();
        QJsonArray candidates;
        if (stored["scene"] != sceneKey(view.scene())) return candidates;
        const auto section = objectKey(&body);
        for (auto it = stored.constBegin(); it != stored.constEnd(); ++it) {
            const auto entry = it.value().toObject();
            if (entry["section"] != section) continue;
            for (const auto &candidate : entry["opaque_fill_candidates"].toArray())
                if (!candidates.contains(candidate)) candidates.append(candidate);
        }
        return candidates;
    }

  private:
    static constexpr const char *evidenceProperty = "openGateLaneBackgroundEvidence";
    static constexpr int maximumRowsPerCapture = 64;
    static constexpr int maximumLoggedCaptures = 64;
    static constexpr int maximumCandidates = 8;
    struct Row {
        QRectF strip, exposed, nativeStrip;
        QString body;
        QPointer<QGraphicsObject> header;
        QJsonArray candidates;
        bool trackHeader;
        QPointer<QGraphicsView> section;
    };
    struct Sample {
        QPointer<QGraphicsObject> header;
        QRectF strip, exposed, nativeStrip;
        bool trackHeader;
    };
    QPointer<QGraphicsView> root;
    QPointer<QGraphicsScene> captured;
    QVector<Sample> reported;
    int captures = 0;
    QTransform inverse;
    QVector<Row> rows;

    QVector<Sample>::iterator reportedRow(QGraphicsObject *header, bool trackHeader) {
        return std::find_if(reported.begin(), reported.end(), [&](const Sample &candidate) {
            return candidate.header == header && candidate.trackHeader == trackHeader;
        });
    }

    void remember(const Row &row) {
        const auto previous = reportedRow(row.header, row.trackHeader);
        const Sample sample{row.header, row.strip, row.exposed, row.nativeStrip, row.trackHeader};
        if (previous != reported.end()) *previous = sample;
        else reported.append(sample);
    }

    void sample(const QRectF &strip, const QRectF &area, const QString &body,
                QGraphicsObject *header, bool trackHeader, QGraphicsView *section = nullptr,
                QRectF nativeStrip = {}) {
        if (!header || rows.size() >= maximumRowsPerCapture) return;
        if (nativeStrip.isEmpty()) nativeStrip = strip;
        const auto exposed = strip.intersected(area);
        if (exposed.width() < 2.0 || exposed.height() < 2.0) return;
        const auto previous = reportedRow(header, trackHeader);
        if (previous != reported.end() && previous->strip == strip && previous->nativeStrip == nativeStrip &&
            previous->exposed.contains(exposed)) return;
        rows.append({strip, exposed, nativeStrip, body, header, {}, trackHeader, section});
    }

    static QString objectKey(const QObject *object, bool trackHeader = false) {
        const auto address = QString::number(quintptr(object), 16);
        return trackHeader ? address + "-header" : address;
    }
    static QString sceneKey(const QGraphicsScene *scene) { return objectKey(scene); }
    static QJsonArray bounds(QRectF rect) {
        return {rect.x(), rect.y(), rect.width(), rect.height()};
    }
};
} // namespace Unbound
