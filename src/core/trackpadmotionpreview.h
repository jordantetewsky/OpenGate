// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadphysics.h"
#include "trackpadgestureart.h"
#include <QPainter>
#include <QTimer>
#include <QWidget>

namespace Unbound {
// Local simulation of the same physics engine used by native jog. The preview
// never submits a Resolve command; its timer exists only during a visible run.
class TrackpadMotionPreview : public QWidget {
public:
    explicit TrackpadMotionPreview(QWidget *parent):QWidget(parent),physics(TrackpadPhysics::Settings{}) {
        setMinimumSize(240,220);timer.setInterval(16);
        connect(&timer,&QTimer::timeout,this,[this]{advance();});
    }
    void selectGesture(QString value,QString label){gesture=std::move(value);action=std::move(label);play(0.75);update();}
    void configure(TrackpadPhysics::Settings settings){motion=settings;reset();}
    void play(double turnsPerSecond) {
        if(!isVisible())return;
        reset();speed=turnsPerSecond;auto simulation=motion;simulation.three=gesture.contains("clockwise")?TrackpadPhysics::Mode::Circular:TrackpadPhysics::Mode::Linear;simulation.threeVertical=true;physics.configure(simulation);timer.start();
    }
protected:
    void hideEvent(QHideEvent *) override {timer.stop();}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),palette().color(QPalette::Window));
        const QRectF canvas(12,12,width()-24,height()-48);
        p.setPen(QPen(QColor(105,115,126),1));p.setBrush(QColor(40,44,50));p.drawRoundedRect(canvas,9,9);
        const QRectF pad(canvas.left()+canvas.width()*.70,canvas.top()+8,canvas.width()*.26,canvas.height()-16);
        const auto center=pad.center();const double radius=std::min(pad.width(),pad.height())*.25;
        const auto point=center+QPointF(radius*(gesture.contains("clockwise")?std::cos(angle):horizontal()*progress()),radius*(gesture.contains("clockwise")?std::sin(angle):vertical()*progress()));
        p.setPen(Qt::NoPen);p.setBrush(QColor(98,179,244));
        for(int i=-1;i<=1;++i)p.drawEllipse(point+QPointF(i*15,0),6,6);
        TrackpadGestureArt::draw(p,QRectF(canvas.left()+4,canvas.top()+4,canvas.width()*.68,canvas.height()-8),action,angle,false);
        p.setPen(QColor(218,223,230));p.drawText(QRect(0,height()-32,width(),24),Qt::AlignCenter,action);

    }
private:
    TrackpadPhysics::Settings motion;
    TrackpadPhysics physics;
    QTimer timer;
    double angle=0,time=0,speed=0.5;
    int total=0;
    QString gesture="clockwise",action="Timeline Jog";
    double progress() const{return std::min(1.0,time*speed)*2-1;}
    int horizontal() const{return gesture=="left"?-1:gesture=="right"?1:0;}
    int vertical() const{return gesture=="up"?-1:gesture=="down"?1:0;}
    void reset(){timer.stop();physics.configure(motion);angle=0;time=0;total=0;update();}
    void advance() {
        time+=0.016;angle=(gesture=="counterclockwise"?1:-1)*time*speed*6.283185307179586;
        total+=physics.sample({time,0.5+0.20*(gesture.contains("clockwise")?std::cos(angle):horizontal()*progress()),0.5+0.20*(gesture.contains("clockwise")?std::sin(angle):-vertical()*progress()),3,1});
        if(time>=1/speed)timer.stop();
        update();
    }
};
}
