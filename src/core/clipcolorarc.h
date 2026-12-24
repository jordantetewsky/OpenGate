// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetpaint.h"
#include "colordisplaysettings.h"
#include <QPainterPath>
#include <QVariantAnimation>
#include <functional>

namespace Unbound {
// One animated selection, shared by the timeline and the optional monitor.
// The monitor only retains a still frame after a successful assignment.
class ClipColorArc {
public:
    struct Swatch { ColorPreset paint; QString category; };
    struct Frame {
        QVector<Swatch> swatches;
        int index = -1;
        double offset = 0;
        bool active = false;
    };
    using Observer = std::function<void(const Frame &)>;
    using Hits = QVector<QPair<QPainterPath, int>>;
    explicit ClipColorArc(std::function<void()> repaint) : repaint(std::move(repaint)) {
        animation.setDuration(110);
        animation.setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(&animation, &QVariantAnimation::valueChanged, [this](const QVariant &value) {
            frame.offset = value.toDouble();
            publish();
        });
    }
    void start(const QVector<Swatch> &swatches, int selected) {
        frame = {swatches, selected, 0, true};
        publish();
    }
    void select(int index, int steps) {
        animation.stop();
        frame.index = index;
        const int count = frame.swatches.size();
        if (steps > count / 2) steps -= count;
        if (steps < -count / 2) steps += count;
        animation.setStartValue(qBound(-5., frame.offset + steps, 5.));
        animation.setEndValue(0.);
        animation.start();
        publish();
    }
    void finish(bool applied) {
        animation.stop();
        frame.active = false;
        frame.offset = 0;
        if (!applied) frame = {};
        publish();
        current() = {};
    }
    static void observe(Observer callback) {
        observer() = std::move(callback);
        if (observer() && current().active) observer()(current());
    }
    static void draw(QPainter &p, const QRectF &area, const Frame &frame,
                     ColorPresetPaint &paint, Hits *hits = nullptr) {
        if (hits) hits->clear();
        const int count = frame.swatches.size();
        if (frame.index < 0 || frame.index >= count || area.height() < 55 || area.width() < 70) return;
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        const auto center = area.center().x();
        const double radius = std::min({(area.width()-16)/2., area.height()-46., hits ? 126. : 185.});
        const int span = qBound(2, qRound(radius/27.), 8);
        const double step = 1.5707963267948966 / span;
        const double width = std::min(45., radius * step - 4.);
        const double height = std::min(32., width * .75);
        const bool textures = ColorDisplaySettings::showTextures();
        const auto &chosen = frame.swatches[frame.index];
        for (int relative = -span-1; relative <= span+1; ++relative) {
            if (relative < -((count-1)/2) || relative > count/2) continue;
            const double angle = (relative + frame.offset) * step;
            if (std::abs(angle) > 1.5707963267948966 + .001) continue;
            const int item = (frame.index + relative + count) % count;
            const auto &swatch = frame.swatches[item];
            const double y = area.top() + height/2 + 4 + radius * (1 - std::cos(angle));
            QTransform transform;
            transform.translate(center + radius * std::sin(angle), y);
            transform.rotate(angle * 57.29577951308232);
            const QRectF box(-width/2, -height/2, width, height);
            p.save();
            p.setTransform(transform, true);
            p.setOpacity(swatch.paint.opaque() ? 1. : .35);
            paint.fill(p, box, swatch.paint, {}, textures);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor("#101114"), 2));
            p.drawRect(box);
            if (relative == 0) {
                p.setPen(QPen(Qt::white, 2));
                p.drawRect(box.adjusted(1,1,-1,-1));
            }
            p.restore();
            if (hits) {
                QPainterPath path;
                path.addRect(box);
                hits->append({transform.map(path), item});
            }
        }
        const auto label = [&](const QString &text, double top, QColor ink) {
            const auto bounds = QRectF(center-radius*.99, top, radius*1.98, 20);
            const auto visible = p.fontMetrics().elidedText(text, Qt::ElideRight, int(bounds.width()));
            p.setPen(QColor(0,0,0,230));
            for (const auto &shift : {QPointF(-1,0), QPointF(1,0), QPointF(0,1), QPointF(0,-1)})
                p.drawText(bounds.translated(shift), Qt::AlignCenter, visible);
            p.setPen(ink);
            p.drawText(bounds, Qt::AlignCenter, visible);
        };
        const double top = area.top() + height + 10;
        label(chosen.paint.name, top, Qt::white);
        if (radius > 65)
            label(chosen.paint.opaque() ? chosen.category : QStringLiteral("Preview only"),
                  top + 21, QColor("#d1d5db"));
        p.restore();
    }
    const Frame &state() const { return frame; }
private:
    static Observer &observer() { static Observer callback; return callback; }
    static Frame &current() { static Frame value; return value; }
    void publish() {
        current() = frame;
        repaint();
        if (observer()) observer()(frame);
    }
    Frame frame;
    std::function<void()> repaint;
    QVariantAnimation animation;
};
}
