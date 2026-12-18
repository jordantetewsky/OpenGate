// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/timelinetrackheightdamage.h"

namespace OpenGateTest {
class ResizableTrackHeader : public QGraphicsObject {
public:
    QRectF boundingRect() const override { return {0, 0, 200, height}; }
    void paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *) override {}
    void resize(qreal next) { prepareGeometryChange(); height = next; }
private:
    qreal height = 60;
};

inline bool trackHeightDamageChecks() {
    QGraphicsScene scene;
    scene.setSceneRect(0, 0, 800, 600);
    QGraphicsView view(&scene);
    view.resize(800, 600);
    auto section = scene.addWidget(new QWidget);
    section->setGeometry(QRectF(0, 100, 200, 200));
    QGraphicsScene headers;
    auto row = new ResizableTrackHeader;
    headers.addItem(row);
    Unbound::TimelineTrackHeaderLayout layout;
    layout.nativeWidth = 200;
    const auto bounds = view.viewportTransform().mapRect(QRectF(0, 100, 200, 60));
    layout.nativeHeaderRows.append({row, bounds, section, bounds});
    const QPointF edge(bounds.center().x(), bounds.bottom());
    const QMouseEvent press(QEvent::MouseButtonPress, edge, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    Unbound::TimelineTrackHeightDamage damage;
    damage.beforePointer(press, edge, view, layout);
    if (damage.afterPointer(QEvent::MouseMove, view)) return false;
    row->resize(110);
    const auto grown = damage.afterPointer(QEvent::MouseMove, view);
    if (!grown || grown->top() != 100 || grown->bottom() != 300 || grown->width() <= 200) return false;
    row->resize(40);
    if (damage.afterPointer(QEvent::MouseMove, view) != grown) return false;
    section->moveBy(0, 20);
    row->resize(70);
    if (damage.afterPointer(QEvent::MouseMove, view)) return false;
    const auto center = bounds.center();
    damage.beforePointer(press, center, view, layout);
    row->resize(80);
    return !damage.afterPointer(QEvent::MouseMove, view);
}
}
