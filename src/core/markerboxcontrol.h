// SPDX-License-Identifier: MIT
#pragma once
#include <QToolButton>
#include <QPainter>

namespace Unbound {
// Compact inline controls. The glyphs remain distinct when the active
// colors are unavailable or when a marker itself has a similar hue.
class MarkerBoxControl final : public QToolButton {
public:
    enum Kind {Close,Timecode,KeepAbove,Fields};
    MarkerBoxControl(QWidget *parent,Kind kind,const QString &label):QToolButton(parent),kind(kind) {
        setFixedSize(22,22);
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setToolTip(label);
        setAccessibleName(label);
        setCheckable(kind==Timecode || kind==KeepAbove);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(width()*.5,height()*.5);
        painter.scale(width()/22.,height()/22.);
        if(kind==Fields) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(underMouse()?Qt::white:QColor("#b9bbc1"));
            for(int x:{-5,0,5})painter.drawEllipse(QPointF(x,0),1.35,1.35);
            return;
        }
        QColor color=kind==Close?QColor("#ee605a"):kind==Timecode?QColor("#d88948"):QColor("#59a6c7");
        if(kind!=Close && !isChecked())color=QColor("#73767c");
        if(underMouse())color=color.lighter(115);
        if(isDown())color=color.darker(125);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(),6.5,6.5);
        painter.setPen(QPen(QColor("#202126"),1.4,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        if(kind==Close) {
            painter.drawLine(QPointF(-2.5,-2.5),QPointF(2.5,2.5));
            painter.drawLine(QPointF(-2.5,2.5),QPointF(2.5,-2.5));
        } else if(kind==Timecode) {
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(),4,4);
            painter.drawLine(QPointF(),QPointF(0,-2.5));
            painter.drawLine(QPointF(),QPointF(2,1));
        } else {
            painter.drawLine(QPointF(-2.5,-3),QPointF(2.5,-3));
            painter.drawLine(QPointF(-1.5,-3),QPointF(-1.5,0));
            painter.drawLine(QPointF(1.5,-3),QPointF(1.5,0));
            painter.drawLine(QPointF(-3,0),QPointF(3,0));
            painter.drawLine(QPointF(),QPointF(0,4));
        }
    }
private:
    Kind kind;
};
}
