// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsObject>
#include <QPainter>
#include "../../../src/core/timelineplayhead.h"

// Exercise the native graphics item contract through actual Qt damage and
// paint events. The test owns the artwork, as Resolve does in production.
class UiTiNeedleItem : public QGraphicsObject {
    Q_OBJECT
public:
    using Role=Unbound::TimelinePlayhead::Role;
    Role role=Role::Parked;
    int paints=0;
    QRectF boundingRect() const override {return {-4,0,8,260};}
    void paint(QPainter *p,const QStyleOptionGraphicsItem *,QWidget *) override {
        ++paints;
        p->fillRect(boundingRect(),role==Role::Program?Qt::red:role==Role::Source?Qt::blue:Qt::gray);
    }
};
