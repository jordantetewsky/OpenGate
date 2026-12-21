// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmonitorfeed.h"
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
        const auto fg=palette().color(QPalette::WindowText),accent=palette().color(QPalette::Highlight);
        auto surface=QRectF(12,12,width()-24,height()-65);
        p.setPen(QPen(fg.darker(170),1));p.setBrush(palette().color(QPalette::Base));p.drawRoundedRect(surface,5,5);
        const QPointF center=surface.center();const double radius=std::min(surface.width(),surface.height())*0.33;
        if(frame.action=="Native jog") {
            p.setBrush(Qt::NoBrush);p.drawEllipse(center,radius,radius);p.setPen(QPen(accent,3));
            p.drawLine(center+QPointF(radius*std::cos(angle),radius*std::sin(angle)),
                center+QPointF(radius*0.7*std::cos(angle),radius*0.7*std::sin(angle)));
        } else if(frame.action=="Audio Level") {
            const auto meter=surface.adjusted(surface.width()*0.44,10,-surface.width()*0.44,-10);
            p.fillRect(meter,palette().color(QPalette::Mid));const auto filled=meter.adjusted(0,meter.height()*(0.5-0.45*std::tanh(angle)),0,0);p.fillRect(filled,accent);
        } else if(!frame.action.isEmpty()) {
            // A direction marker follows command motion, with a modest pulse
            // proportional to the emitted increments.
            const auto end=center+QPointF((frame.x-0.5)*surface.width()*0.65,(0.5-frame.y)*surface.height()*0.65);
            p.setPen(QPen(accent,2+std::min(4,std::abs(frame.delta))));p.drawLine(center,end);
        }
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
