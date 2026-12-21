// SPDX-License-Identifier: MIT
#pragma once
#include <QPainter>
#include <cmath>

namespace Unbound {
// Shared illustration of the assigned action; independent of Resolve state.
class TrackpadGestureArt {
public:
    static void draw(QPainter &p,QRectF area,const QString &action,double phase) {
        const QColor accent(98,179,244), muted(85,94,106);
        const auto name=action.toLower();
        const auto center=area.center();
        const double w=area.width(),h=area.height(),shift=std::sin(phase);
        p.setPen(QPen(muted,1));p.setBrush(QColor(37,40,46));p.drawRoundedRect(area,8,8);
        if(name.contains("audio") || name.contains("gain") || name.contains("db")) {
            QRectF meter(center.x()-w*.30,center.y()-h*.11,w*.60,h*.22);
            p.fillRect(meter,QColor(66,72,79));meter.setWidth(meter.width()*(.5+.36*shift));
            p.fillRect(meter,accent);
            p.setPen(QColor(220,225,232));p.drawText(area.adjusted(0,h*.50,0,0),Qt::AlignCenter,QString::number(shift*6,'f',1)+" dB");
        } else if(name.contains("jog") || name.contains("shuttle") || name.contains("scroll") ||
                  name.contains("clip") || name.contains("roll") || name.contains("trim") || name.contains("zoom") || name.contains("split")) {
            const double x=area.left()+w*.10,y=area.top()+h*.30,tw=w*.80;
            p.setPen(QPen(muted,1));for(int i=0;i<=12;++i){const auto tick=x+tw*i/12;p.drawLine(QPointF(tick,y-h*.12),QPointF(tick,y-h*.05));}
            const bool move=name.contains("drag") || name.contains("move");
            const bool trim=name.contains("trim") || name.contains("roll");
            const bool zoom=name.contains("zoom");
            const double delta=shift*tw*.10;
            for(int i=0;i<3;++i){
                QRectF clip(x+i*tw/3,y,tw/3-3,h*.29);
                if(move && i==1)clip.translate(delta,0);
                if(trim && i==1)clip.setRight(clip.right()+delta);
                if(trim && i==2)clip.setLeft(clip.left()+delta);
                if(zoom) {clip.setWidth(clip.width()*(1+.22*shift));clip.translate((i-1)*delta,0);}
                p.setPen(Qt::NoPen);p.setBrush(i==1?accent:QColor(74,99,126));p.drawRoundedRect(clip,3,3);
            }
            const double playhead=center.x()+(move||trim?0:delta);
            p.setPen(QPen(QColor(246,105,98),2));p.drawLine(QPointF(playhead,y-h*.16),QPointF(playhead,y+h*.42));
        } else if(name.contains("color") || name.contains("trackball")) {
            QConicalGradient gradient(center,0);gradient.setColorAt(0,Qt::red);gradient.setColorAt(.33,Qt::blue);gradient.setColorAt(.66,Qt::green);gradient.setColorAt(1,Qt::red);
            const double radius=std::min(w,h)*.30;p.setBrush(gradient);p.setPen(Qt::NoPen);p.drawEllipse(center,radius,radius);
            p.setBrush(Qt::white);p.drawEllipse(center+QPointF(shift*radius*.6,std::cos(phase)*radius*.6),5,5);
        } else if(!action.isEmpty() && name!="unassigned") {
            p.setPen(QPen(accent,3,Qt::SolidLine,Qt::RoundCap));const double x=center.x()+shift*w*.23;
            p.drawLine(QPointF(center.x(),center.y()),QPointF(x,center.y()));
            p.setBrush(accent);p.setPen(Qt::NoPen);p.drawEllipse(QPointF(x,center.y()),6,6);
        }
    }
};
}
