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
        setObjectName("trackpadMotionPreview");setMinimumSize(200,112);setMaximumSize(250,142);setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);timer.setInterval(16);
        connect(&timer,&QTimer::timeout,this,[this]{advance();});
    }
    QSize sizeHint() const override {return QSize(230,132);}
    void selectGesture(QString value,QString label,int count=3){
        if(gesture==value && action==label && fingers==count)return;
        fingers=count;gesture=std::move(value);action=std::move(label);restart();
    }
    void configure(TrackpadPhysics::Settings settings){motion=settings;restart();}
    void setPreviewSpeed(double value){speed=value;restart();}
private:
    bool assigned() const{return !gesture.isEmpty() && !action.isEmpty() && action!=tr("Unassigned");}
    void restart() {
        reset();if(!isVisible() || !assigned())return;
        startCycle();
        timer.start();
    }
    void startCycle() {
        time=0;
        released=false;
        rest=0;
        auto simulation=motion;simulation.three=gesture.contains("clockwise")?TrackpadPhysics::Mode::Circular:TrackpadPhysics::Mode::Linear;simulation.four=simulation.three;simulation.threeVertical=true;simulation.fourVertical=true;if(!isJog())simulation.flickHalfLife=0;physics.configure(simulation);
    }
protected:
    void showEvent(QShowEvent *) override {restart();}
    void hideEvent(QHideEvent *) override {timer.stop();}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),palette().color(QPalette::Window));
        const auto canvasWidth=std::max(1,width()-24);
        const auto canvasHeight=std::max(1.,std::min(double(height()-48),canvasWidth*.72));
        const QRectF canvas(12,(height()-32-canvasHeight)/2.,canvasWidth,canvasHeight);
        p.setPen(QPen(QColor(105,115,126),1));p.setBrush(QColor(19,23,27));p.drawRoundedRect(canvas,9,9);
        if(!assigned()){
            p.setPen(QColor(160,167,177));p.drawText(canvas,Qt::AlignCenter,gesture.isEmpty()?tr("Select a gesture"):tr("Unassigned"));return;
        }
        const QRectF pad=QRectF(canvas.left()+canvas.width()*.70,canvas.top()+8,canvas.width()*.26,canvas.height()-16);
        TrackpadGestureArt::Trails trails;
        for(int finger=0;!gesture.isEmpty() && finger<fingers;++finger){
            for(int step=0;step<=24;++step){
                const double fraction=std::min(1.,time*speed)*step/24.;
                const double turn=(gesture=="counterclockwise"?-1:1)*fraction*6.283185307179586;
                const double x=gesture.contains("clockwise")?std::cos(turn):horizontal()*(fraction*2-1);
                const double y=gesture.contains("clockwise")?std::sin(turn):vertical()*(fraction*2-1);
                trails[finger].append(QPointF(.5+x*.22+(finger-(fingers-1)*.5)*.16,.5+y*.22+(finger-(fingers-1)*.5)*.09));
            }
        }
        TrackpadGestureArt::drawTouches(p,pad,trails,released?0:fingers);
        TrackpadGestureArt::draw(p,QRectF(canvas.left()+4,canvas.top()+4,canvas.width()*.68,canvas.height()-8),action,angle,false,clickPulse);
        p.setPen(QColor(218,223,230));p.drawText(QRect(0,height()-32,width(),24),Qt::AlignCenter,action);

    }
private:
    TrackpadPhysics::Settings motion;
    TrackpadPhysics physics;
    QTimer timer;
    double angle=0,time=0,speed=0.75,rest=0;
    int total=0,fingers=3;
    bool released=false,clickPulse=false;
    QString gesture="clockwise",action="Timeline Jog";
    bool isJog() const{return action.contains("jog",Qt::CaseInsensitive) || action.contains("scrub",Qt::CaseInsensitive);}
    double progress() const{return std::min(1.0,time*speed)*2-1;}
    int horizontal() const{return gesture=="left"?-1:gesture=="right"?1:0;}
    int vertical() const{return gesture=="up"?-1:gesture=="down"?1:0;}
    void reset(){timer.stop();physics.configure(motion);angle=0;time=0;total=0;released=false;clickPulse=false;update();}
    void advance() {
        if (rest > 0) {
            rest -= 0.016;
            if (rest > 0) return;
            startCycle();
        }
        time+=0.016;int delta=0;
        if(released)delta=physics.tick(time);
        else {
            const double turn=(gesture=="counterclockwise"?-1:1)*time*speed*6.283185307179586;
            const int direction=gesture.contains("clockwise")?(gesture=="counterclockwise"?-1:1):horizontal()?horizontal():-vertical();
            angle=direction*time*speed*6.283185307179586;
            delta=physics.sample({time,0.5+0.20*(gesture.contains("clockwise")?std::cos(turn):horizontal()*progress()),0.5+0.20*(gesture.contains("clockwise")?-std::sin(turn):-vertical()*progress()),fingers,1});
            if(time>=1/speed){released=true;physics.sample({time,0,0,0,0});}
        }
        total+=delta;clickPulse=isJog() && delta!=0;
        if(isJog())angle=total*6.283185307179586/32.;
        if(released && !physics.moving())rest=0.16;
        update();
    }
};
}
