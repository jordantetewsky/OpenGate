// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmonitorfeed.h"
#include "trackpadgestureart.h"
#include <QPainter>
#include <cmath>
#include <algorithm>
#include <QTimer>
#include <QWidget>
#include <QCheckBox>
#include <QResizeEvent>

namespace Unbound {
// A real-time view of the admitted gesture and command. No timer or feed
// subscription survives a hide; paint requests are coalesced only when visible.
class TrackpadGestureMonitor : public QWidget {
public:
    explicit TrackpadGestureMonitor(QWidget *parent):QWidget(parent) {
        setMinimumSize(240,200);sticky=new QCheckBox(tr("Keep last mapped tool visible"),this);sticky->setChecked(true);connect(sticky,&QCheckBox::toggled,this,[this]{update();});redraw.setSingleShot(true);redraw.setInterval(33);
        connect(&redraw,&QTimer::timeout,this,[this]{update();});
    }
    ~TrackpadGestureMonitor() override {if(subscribed)TrackpadMonitorFeed::subscribe({});}
protected:
    void showEvent(QShowEvent *) override {
        subscribed=true;TrackpadMonitorFeed::subscribe([this](const auto &next){
            if(next.fingers>0 && frame.fingers==0){trails={};angle=0;}
            const bool pinch=next.fingers==2 && next.magnification!=0;
            if(pinch && !frame.magnification){trails={};angle=0;}
            frame=next;angle+=next.delta*0.06;
            if(pinch){
                angle=std::clamp(angle+next.magnification*3.,-2.,2.);
                if(frame.pointCount!=2){
                    const auto spacing=float(std::clamp(.17*std::exp(angle*.4),.06,.40));
                    frame.points={.5f-spacing,.5f,.5f+spacing,.5f};frame.pointCount=2;
                }
            }
            if(!next.action.isEmpty())lastAction=next.action;
            for(int i=0;i<frame.pointCount && i<4;++i){auto &trail=trails[i];trail.append(QPointF(frame.points[i*2],1-frame.points[i*2+1]));if(trail.size()>48)trail.removeFirst();}
            if(!redraw.isActive())redraw.start();
        });
        update();
    }
    void hideEvent(QHideEvent *) override {
        if(subscribed)TrackpadMonitorFeed::subscribe({});subscribed=false;redraw.stop();frame={};angle=0;trails={};lastAction.clear();
    }
    void resizeEvent(QResizeEvent *event) override {sticky->setGeometry(10,height()-25,width()-20,22);QWidget::resizeEvent(event);}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),palette().color(QPalette::Window));
        const auto fg=palette().color(QPalette::WindowText);
        const double canvasHeight=std::max(40.,std::min(double(height()-85),width()*.64));
        const double top=std::max(30.,(height()-45-canvasHeight)/2);
        const QRectF canvas(12,top,width()-24,canvasHeight);
        auto surface=QRectF(canvas.left()+canvas.width()*.70,canvas.top()+8,canvas.width()*.26,canvas.height()-16);
        p.setPen(QPen(QColor(105,115,126),1));p.setBrush(QColor(19,23,27));p.drawRoundedRect(canvas,5,5);
        const bool active=frame.fingers>=3 || (frame.fingers==2 && frame.magnification!=0);
        const QString action=active && !frame.action.isEmpty()?frame.action:sticky->isChecked()?lastAction:QString();
        TrackpadGestureArt::draw(p,QRectF(canvas.left()+4,canvas.top()+4,canvas.width()*.68,canvas.height()-8),action,angle,false);
        if(active || sticky->isChecked())TrackpadGestureArt::drawTouches(p,surface,trails,frame.pointCount);
        p.setPen(fg);p.drawText(QRect(10,4,width()-20,23),Qt::AlignLeft|Qt::AlignVCenter,active?tr("%1-finger · %2").arg(frame.fingers).arg(frame.gesture.isEmpty()?tr("Recognizing gesture"):frame.gesture):tr("Waiting for gesture"));
        p.drawText(QRect(10,height()-47,width()-20,20),Qt::AlignLeft|Qt::AlignVCenter,action+(frame.delta?tr("  ·  %1 increments").arg(frame.delta):QString()));
    }
private:
    TrackpadMonitorFeed::Frame frame;TrackpadGestureArt::Trails trails;QCheckBox *sticky;QString lastAction;
    QTimer redraw;
    bool subscribed=false;
    double angle=0;
};
}
