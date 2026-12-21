// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadphysics.h"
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
    void configure(TrackpadPhysics::Settings settings){motion=settings;reset();}
    void play(double turnsPerSecond) {
        if(!isVisible())return;
        reset();speed=turnsPerSecond;motion.three=TrackpadPhysics::Mode::Circular;physics.configure(motion);timer.start();
    }
protected:
    void hideEvent(QHideEvent *) override {timer.stop();}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const auto fg=palette().color(QPalette::Text),base=palette().color(QPalette::Base),accent=palette().color(QPalette::Highlight);
        p.fillRect(rect(),base);p.setPen(QPen(fg.darker(170),2));
        const QPointF center(width()/2.0,height()*0.42);const double radius=std::min(width()*0.32,height()*0.30);
        p.drawEllipse(center,radius,radius);
        p.setPen(QPen(accent,3));p.drawLine(center+QPointF(radius*std::cos(angle),-radius*std::sin(angle)),
                                         center+QPointF(radius*0.72*std::cos(angle),-radius*0.72*std::sin(angle)));
        p.setPen(fg);p.drawText(QRect(0,int(height()*0.77),width(),30),Qt::AlignCenter,tr("%1 jog increments").arg(total));
        p.setPen(QPen(fg.darker(170),1));p.drawRect(rect().adjusted(0,0,-1,-1));
    }
private:
    TrackpadPhysics::Settings motion;
    TrackpadPhysics physics;
    QTimer timer;
    double angle=0,time=0,speed=0.5;
    int total=0;
    void reset(){timer.stop();physics.configure(motion);angle=0;time=0;total=0;update();}
    void advance() {
        time+=0.016;angle=-time*speed*6.283185307179586;
        total+=physics.sample({time,0.5+0.20*std::cos(angle),0.5+0.20*std::sin(angle),3,1});
        if(time>=1/speed)timer.stop();
        update();
    }
};
}
