// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QTimer>
#include "diagnostics.h"
#include "latencystats.h"

namespace Unbound {
// Measure a manually reproduced vertical drag on the managed Edit timeline.
class TimelineDragPaintProbe final : public QObject {
public:
    explicit TimelineDragPaintProbe(QWidget &viewport) : QObject(&viewport) {
        viewport.installEventFilter(this);
    }

    bool measuring() const { return active && pendingMoves > 0; }

    void painted(qint64 cpuTime, qint64 pixels, qint64 canvasPixels, int captureRegions,
                 int sceneRenders, bool laneTintPainted) {
        if (!measuring()) return;
        inputToPaint.add(input.nsecsElapsed());
        cpu.add(cpuTime);
        maxPixels = qMax(maxPixels, pixels);
        if (canvasPixels > 0)
            maxRasterFraction = qMax(maxRasterFraction, double(pixels) / double(canvasPixels));
        if (laneTintPainted) ++tintedPaints;
        regions += captureRegions;
        renders += sceneRenders;
        coalescedMoves += pendingMoves - 1;
        pendingMoves = 0;
    }

protected:
    bool eventFilter(QObject *, QEvent *event) override {
        if (event->type() == QEvent::Hide) {
            finish();
            return false;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            finish();
            const auto mouse = static_cast<QMouseEvent *>(event);
            active = mouse->button() == Qt::LeftButton &&
                (qEnvironmentVariableIntValue("OPENGATE_EDIT_DRAG_PROBE") == 1 ||
                 QFile::exists(diagnosticDirectory() + "/edit-drag-probe.enabled"));
            previousY = mouse->localPos().y();
            ++gesture;
        } else if (active && event->type() == QEvent::MouseMove) {
            const auto mouse = static_cast<QMouseEvent *>(event);
            if (!mouse->buttons().testFlag(Qt::LeftButton)) return false;
            const auto y = mouse->localPos().y();
            if (y == previousY) return false;
            if (y > previousY) ++down; else ++up;
            previousY = y;
            input.start();
            ++pendingMoves;
        } else if (active && event->type() == QEvent::MouseButtonRelease) {
            const auto mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() != Qt::LeftButton) return false;
            const auto finished = gesture;
            QTimer::singleShot(150, this, [this, finished] {
                if (finished == gesture) finish();
            });
        }
        return false;
    }

private:
    void finish() {
        if (active && (up || down))
            logEvent("timeline.vertical-drag.paint-probe", {
                {"up_moves", up}, {"down_moves", down}, {"coalesced_moves", coalescedMoves},
                {"moves_without_observed_paint", pendingMoves}, {"input_to_paint", inputToPaint.summary()},
                {"cpu_paint", cpu.summary()}, {"max_raster_pixels_per_paint", double(maxPixels)},
                {"max_raster_fraction", maxRasterFraction}, {"paint_samples_with_lane_tint", tintedPaints},
                {"capture_regions", regions}, {"scene_renders", renders},
                {"repeat_scene_renders", qMax(0, renders - regions)}});
        active = false;
        up = down = pendingMoves = coalescedMoves = regions = renders = 0;
        maxPixels = 0;
        maxRasterFraction = 0;
        tintedPaints = 0;
        inputToPaint.clear();
        cpu.clear();
    }

    bool active = false;
    unsigned gesture = 0;
    int up = 0, down = 0, pendingMoves = 0, coalescedMoves = 0, regions = 0, renders = 0;
    qint64 maxPixels = 0;
    double maxRasterFraction = 0;
    int tintedPaints = 0;
    qreal previousY = 0;
    QElapsedTimer input;
    LatencyStats inputToPaint, cpu;
};
} // namespace Unbound
