// SPDX-License-Identifier: MIT
#pragma once
#include "clipcolorarc.h"
#include <QMouseEvent>
#include <QWidget>

namespace Unbound {
// The transparent timeline surface owns hit testing. The arc owns animation.
class ClipColorSelectorView : public QWidget {
public:
    using Swatch = ClipColorArc::Swatch;
    explicit ClipColorSelectorView(QWidget *parent) : QWidget(parent), arc([this]{ update(); }) {
        setObjectName("openGateClipColorSelector");
        setFocusPolicy(Qt::NoFocus);
        setAutoFillBackground(false);
        setAttribute(Qt::WA_OpaquePaintEvent, false);
        if (auto display = ColorDisplaySettings::shared())
            display->subscribe(this, [this](bool) { update(); });
    }
    std::function<void(int)> chosen;
    std::function<void()> applied, dismissed;
    void setPalette(const QVector<Swatch> &value,int selected) { arc.start(value, selected); }
    void select(int value,int steps) { arc.select(value, steps); }
    void finish(bool committed) { arc.finish(committed); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        ClipColorArc::draw(p, rect(), arc.state(), paint, &hits);
    }
    void mousePressEvent(QMouseEvent *event) override {
        event->accept();
        if (event->button() != Qt::LeftButton) return;
        for (const auto &hit : hits) {
            if (!hit.first.contains(event->localPos())) continue;
            if (chosen) chosen(hit.second);
            return;
        }
        if (dismissed) dismissed();
    }
    void mouseDoubleClickEvent(QMouseEvent *event) override {
        event->accept();
        if (event->button()==Qt::LeftButton && applied) applied();
    }
private:
    ClipColorArc arc;
    ClipColorArc::Hits hits;
    ColorPresetPaint paint;
};
}
