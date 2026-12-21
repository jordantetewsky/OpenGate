// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmonitorfeed.h"
#include "trackpadgestureart.h"
#include <QPainter>
#include <cmath>
#include <algorithm>
#include <QTimer>
#include <QWidget>

namespace Unbound {
// A real-time view of the admitted gesture and command. No timer or feed
// subscription survives a hide; paint requests are coalesced only when visible.
class TrackpadGestureMonitor : public QWidget {
public:
    explicit TrackpadGestureMonitor(QWidget *parent):QWidget(parent) {
        setMinimumSize(220,160);redraw.setSingleShot(true);redraw.setInterval(33);
        connect(&redraw,&QTimer::timeout,this,[this]{update();});
    }
    ~TrackpadGestureMonitor() override {if(subscribed)TrackpadMonitorFeed::subscribe({});}
protected:
    void showEvent(QShowEvent *) override {
        subscribed=true;TrackpadMonitorFeed::subscribe([this](const auto &next){
            frame=next;angle+=next.delta*0.06;
            if(!redraw.isActive())redraw.start();
        });
        update();
    }
    void hideEvent(QHideEvent *) override {
        if(subscribed)TrackpadMonitorFeed::subscribe({});subscribed=false;redraw.stop();frame={};angle=0;
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),palette().color(QPalette::Window));
        const auto fg=palette().color(QPalette::WindowText);const QColor accent(98,179,244);
        const double canvasHeight=std::max(40.,std::min(double(height()-65),width()*.46));
        const double top=std::max(12.,(height()-53-canvasHeight)/2);
        const QRectF canvas(12,top,width()-24,canvasHeight);
        auto surface=QRectF(canvas.left()+canvas.width()*.70,canvas.top()+8,canvas.width()*.26,canvas.height()-16);
        p.setPen(QPen(QColor(105,115,126),1));p.setBrush(QColor(40,44,50));p.drawRoundedRect(canvas,5,5);
        TrackpadGestureArt::draw(p,QRectF(canvas.left()+4,canvas.top()+4,canvas.width()*.68,canvas.height()-8),frame.action,angle,false);
        p.setPen(Qt::NoPen);p.setBrush(accent);
        for(int i=0;i<frame.pointCount;++i)p.drawEllipse(QPointF(surface.left()+frame.points[i*2]*surface.width(),surface.bottom()-frame.points[i*2+1]*surface.height()),5,5);
        p.setPen(fg);p.drawText(QRect(10,height()-47,width()-20,20),Qt::AlignLeft|Qt::AlignVCenter,frame.action.isEmpty()?tr("Ready"):frame.action);
        p.drawText(QRect(10,height()-25,width()-20,20),Qt::AlignLeft|Qt::AlignVCenter,tr("%1 fingers   %2").arg(frame.fingers).arg(frame.page));
    }
private:
    TrackpadMonitorFeed::Frame frame;
    QTimer redraw;
    bool subscribed=false;
    double angle=0;
};
}
