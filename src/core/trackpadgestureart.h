// SPDX-License-Identifier: MIT
#pragma once
#include <QPainter>
#include <QPainterPath>
#include <QVector>
#include <array>
#include <algorithm>
#include <cmath>

namespace Unbound {
// Shared illustration of the assigned action; independent of Resolve state.
class TrackpadGestureArt {
public:
    static int selectionDirection(const QString &action) {
        const auto name=action.toLower();
        if(name=="forward on all tracks" || name=="select all after" || name.endsWith("selectallafter"))return 1;
        if(name=="backward on all tracks" || name=="select all before" || name.endsWith("selectallbefore"))return -1;
        return 0;
    }
    using Trails=std::array<QVector<QPointF>,4>;
    static void drawTouches(QPainter &p,const QRectF &area,const Trails &trails,int fingers){
        const QColor blue(87,176,232);
        const auto side=std::min(area.width(),area.height());
        const auto marker=std::clamp(side*.035,3.,12.);
        const QRectF touchArea(area.center()-QPointF(side/2,side/2),QSizeF(side,side));
        const auto point=[&](QPointF normalized){return QPointF(touchArea.left()+normalized.x()*side,touchArea.top()+normalized.y()*side);};
        for(int i=0;i<4;++i){
            const auto &trail=trails[i];if(trail.isEmpty())continue;
            QPainterPath path(point(trail.first()));for(const auto &sample:trail)path.lineTo(point(sample));
            QColor shade=blue;shade.setAlphaF(.45);p.setPen(QPen(shade,std::max(1.,marker*.33),Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);p.drawPath(path);
            if(i>=fingers)continue;
            const auto end=point(trail.last());p.setBrush(QColor(10,20,28));p.setPen(QPen(Qt::white,std::max(1.,marker*.33)));p.drawEllipse(end,marker,marker);p.setPen(Qt::NoPen);p.setBrush(blue);p.drawEllipse(end,marker*.58,marker*.58);
        }
    }
    static void draw(QPainter &p,QRectF area,const QString &action,double phase,bool frame=true,bool click=false) {
        const QColor accent(98,179,244), muted(85,94,106);
        const auto name=action.toLower();
        const auto center=area.center();
        const double w=area.width(),h=area.height(),shift=std::sin(phase),continuousShift=std::clamp(phase/6.283185307179586,-1.,1.);
        if(frame){p.setPen(QPen(muted,1));p.setBrush(QColor(19,23,27));p.drawRoundedRect(area,8,8);}
        if(const int direction=selectionDirection(action)) {
            drawSelection(p,area,direction,std::clamp(continuousShift,0.,1.));
        } else if(name=="vertical drag down" || name=="vertical drag up") {
            const double lane=h*.26;
            const double direction=name.endsWith("up")?-1.:1.;
            const double offset=direction*lane*std::clamp(std::abs(phase)/6.283185307179586,0.,1.);
            p.setPen(QPen(muted,1));
            for(int row=-1;row<=1;++row) {
                const double y=center.y()+row*lane;
                p.drawLine(QPointF(center.x()-w*.4,y),QPointF(center.x()+w*.4,y));
            }
            p.setPen(Qt::NoPen);
            p.setBrush(accent);
            p.drawRoundedRect(QRectF(center.x()-w*.19,center.y()+offset-lane*.35,w*.38,lane*.7),3,3);
        } else if(name.contains("jog") || name.contains("scrub") || name.contains("shuttle") || name=="scrl" || name=="shtl") {
            // ShuttleGlide GestureMonitorCanvasView.drawJogwheel: cyan ring,
            // 32 ticks, gold hub, and signed-motion marker.
            const double diameter=std::min(w,h)*.88;const double stroke=std::max(1.,diameter*.009),markerRadius=std::clamp(diameter*.028,3.,20.);const QColor cyan(66,209,230),blue(87,176,232),gold(235,166,61);
            p.setBrush(Qt::NoBrush);p.setPen(QPen(cyan,stroke));p.drawEllipse(center,diameter/2,diameter/2);
            p.save();p.translate(center);p.rotate(phase*180/3.141592653589793);
            for(int tick=0;tick<32;++tick){p.save();p.rotate(tick*360.0/32);QColor color=blue;color.setAlphaF(tick%4==0?.8:.32);p.setPen(QPen(color,tick%4==0?stroke:stroke*.5));p.drawLine(QPointF(diameter*.37,0),QPointF(diameter*.44,0));p.restore();}
            p.restore();p.setPen(Qt::NoPen);p.setBrush(gold);p.drawEllipse(center,diameter*.28,diameter*.28);
            const auto marker=center+QPointF(std::cos(phase),std::sin(phase))*diameter*.42;
            if(click){p.setPen(Qt::NoPen);p.setBrush(QColor(87,176,232,75));p.drawEllipse(marker,markerRadius*1.7,markerRadius*1.7);}
            p.setBrush(Qt::white);p.drawEllipse(marker,markerRadius,markerRadius);p.setBrush(blue);p.drawEllipse(marker,markerRadius*.70,markerRadius*.70);
        } else if(name.contains("timeline zoom") || name.contains("zoom timeline")) {
            // ShuttleGlide's original Timeline zoom icon with a responsive clip strip.
            const bool zoomIn=name.contains("in") && !name.contains("out");
            const double size=std::min(w,h)*.44,radius=size*.31;
            const QPointF zoomCenter(center.x(),area.top()+h*.38);
            p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(230,230,230),std::max(3.,size*.09),Qt::SolidLine,Qt::RoundCap));
            p.drawEllipse(zoomCenter,radius,radius);p.drawLine(zoomCenter+QPointF(radius*.72,radius*.72),zoomCenter+QPointF(radius*1.55,radius*1.55));
            p.setPen(QPen(accent,std::max(3.,size*.08),Qt::SolidLine,Qt::RoundCap));
            p.drawLine(zoomCenter-QPointF(radius*.45,0),zoomCenter+QPointF(radius*.45,0));
            if(zoomIn)p.drawLine(zoomCenter-QPointF(0,radius*.45),zoomCenter+QPointF(0,radius*.45));
            const double clipWidth=w*.19*std::exp(std::clamp(phase,-1.5,1.5)*.45),trackY=area.top()+h*.72;
            p.save();p.setClipRect(QRectF(area.left()+w*.06,trackY-h*.07,w*.88,h*.18));
            p.setPen(Qt::NoPen);for(int i=-5;i<=5;++i){p.setBrush(i%2?QColor(64,158,125):QColor(56,138,173));p.drawRoundedRect(QRectF(center.x()+i*clipWidth-clipWidth*.5,trackY,clipWidth-2,h*.10),3,3);}
            p.restore();p.setPen(QPen(QColor(245,71,61),2));p.drawLine(QPointF(center.x(),trackY-h*.04),QPointF(center.x(),trackY+h*.15));
        } else if(name.contains("split") || name.contains("blade")) {
            // ShuttleGlide monitor-visuals drawSplitSnip: the scissors close
            // above the separated green clips and the red cut line.
            const double progress=std::clamp(std::abs(phase)/6.283185307179586,0.,1.);
            const double size=std::min(w,h)*.30, separation=w*.09*std::clamp((progress-.24)/.42,0.,1.);
            const double clipHeight=std::max(12.,h*.12),halfWidth=w*.35,railY=area.top()+h*.70;
            p.setPen(Qt::NoPen);p.setBrush(QColor(64,158,125));
            p.drawRoundedRect(QRectF(center.x()-separation-halfWidth,railY-clipHeight/2,halfWidth,clipHeight),3,3);
            p.drawRoundedRect(QRectF(center.x()+separation,railY-clipHeight/2,halfWidth,clipHeight),3,3);
            p.setPen(QPen(QColor(246,72,61),std::max(2.,w*.018)));p.drawLine(QPointF(center.x(),railY-clipHeight*1.15),QPointF(center.x(),railY+clipHeight*1.15));
            const double snip=progress<.34?progress/.34:progress<.52?1-(progress-.34)/.18:0;
            const double spread=size*(.24+(1-snip)*.06),blade=size*(.09+(1-snip)*.10);
            p.save();p.translate(center.x(),area.top()+h*.34);p.rotate(45);
            p.setPen(QPen(QColor(224,224,224),std::max(3.,size*.045),Qt::SolidLine,Qt::RoundCap));p.setBrush(Qt::NoBrush);
            const QPointF pivot(size*.04,size*.02);for(int sign:{-1,1}){p.drawLine(QPointF(-size*.34,sign*spread),pivot);p.drawLine(pivot,QPointF(size*.46,sign*blade));p.drawEllipse(QPointF(-size*.43,sign*spread*1.18),size*.12,size*.12);}
            p.setPen(Qt::NoPen);p.setBrush(QColor(245,168,51));p.drawEllipse(pivot,4,4);p.restore();
        } else if(name.contains("previous clip") || name.contains("next clip") || name.contains("previous edit") || name.contains("next edit") ||
                  name.contains("previous marker") || name.contains("next marker")) {
            // ShuttleGlide monitor-visuals drawClipNavigation: planted playhead,
            // scrolling video strip and miniature audio waveforms.
            const double trackWidth=w*.92,trackHeight=std::min(22.,h*.11),clipWidth=trackWidth*.30,gap=trackWidth*.018;
            const bool markers = name.contains("marker");
            const double direction = name.contains("previous") ? 1 : -1;
            const double offset = std::min(1., std::abs(phase) / 6.283185307179586) *
                                  (clipWidth + gap) * direction;
            const double videoY=center.y()-trackHeight*1.58,audioY=center.y()+trackHeight*.35;
            const QColor colors[]{QColor(56,138,173),QColor(64,158,125),QColor(110,122,173)};
            p.save();p.setClipRect(QRectF(center.x()-trackWidth/2,area.top()+h*.20,trackWidth,h*.60));
            for(int index=-4;index<=4;++index){
                const double x=center.x()+index*(clipWidth+gap)+offset-clipWidth/2;
                if (markers) {
                    const double mid = x + clipWidth / 2;
                    const double top = videoY - trackHeight * .4;
                    p.setPen(Qt::NoPen);
                    p.setBrush(accent);
                    QPolygonF flag;
                    flag << QPointF(mid-5,top) << QPointF(mid+5,top)
                         << QPointF(mid+5,top+7) << QPointF(mid,top+12) << QPointF(mid-5,top+7);
                    p.drawPolygon(flag);
                    p.setPen(QPen(accent,1));
                    p.drawLine(QPointF(mid,top+12), QPointF(mid,audioY+trackHeight*.7));
                    continue;
                }
                p.setPen(Qt::NoPen);p.setBrush(colors[(index+6)%3]);p.drawRoundedRect(QRectF(x,videoY,clipWidth,trackHeight),3,3);
                p.setPen(QPen(QColor(255,255,255,143),1.4));for(double cut:{.36,.72})p.drawLine(QPointF(x+clipWidth*cut,videoY+2),QPointF(x+clipWidth*cut,videoY+trackHeight-2));
                p.setPen(Qt::NoPen);p.setBrush(QColor(31,133,99,217));p.drawRoundedRect(QRectF(x,audioY,clipWidth,trackHeight*.70),2,2);
                p.setPen(QPen(QColor(255,255,255,107),1));for(int sample=0;sample<12;++sample){const double xWave=x+sample*clipWidth/12,amplitude=((sample*7+std::abs(index)*3)%8+2)*trackHeight/22;p.drawLine(QPointF(xWave,audioY+trackHeight*.35-amplitude*.5),QPointF(xWave,audioY+trackHeight*.35+amplitude*.5));}
            }
            p.restore();const QColor red(245,71,61);p.setPen(QPen(red,2.5));p.drawLine(QPointF(center.x(),center.y()-trackHeight*1.95),QPointF(center.x(),center.y()+trackHeight*1.35));
            p.setPen(Qt::NoPen);p.setBrush(red);QPolygonF triangle;triangle<<QPointF(center.x()-5,center.y()-trackHeight*1.95)<<QPointF(center.x()+5,center.y()-trackHeight*1.95)<<QPointF(center.x(),center.y()-trackHeight*1.55);p.drawPolygon(triangle);
            p.setPen(QColor(225,228,231));p.drawText(area.adjusted(0,h*.68,0,0),Qt::AlignCenter,markers ? (direction>0 ? QString("‹ Previous marker") : QString("Next marker ›")) :
                (direction>0 ? QString("‹ Previous clip") : QString("Next clip ›")));
        } else if(name.contains("undo") || name.contains("redo")) {
            const bool redo=name.contains("redo");
            const double radius=std::min(w,h)*.32, direction=redo?-1.:1.;
            const double start=(redo?140.:40.)+direction*std::abs(phase)*180./3.141592653589793;
            const double sweep=direction*270.,end=(start+sweep)*3.141592653589793/180.;
            p.setBrush(Qt::NoBrush);p.setPen(QPen(accent,std::max(2.5,radius*.12),Qt::SolidLine,Qt::RoundCap));
            p.drawArc(QRectF(center.x()-radius,center.y()-radius,radius*2,radius*2),qRound(start*16),qRound(sweep*16));
            const QPointF tip=center+QPointF(std::cos(end),-std::sin(end))*radius;
            const QPointF tangent=QPointF(-std::sin(end),-std::cos(end))*direction;
            const QPointF normal(-tangent.y(),tangent.x());
            const double head=radius*.29;
            QPolygonF arrow;arrow<<tip<<tip-tangent*head+normal*head*.50<<tip-tangent*head-normal*head*.50;
            p.setPen(Qt::NoPen);p.setBrush(Qt::white);p.drawPolygon(arrow);
        } else if(name.contains("audio") || name.contains("gain") || name.contains("db")) {
            QRectF meter(center.x()-w*.30,center.y()-h*.11,w*.60,h*.22);
            p.fillRect(meter,QColor(66,72,79));meter.setWidth(meter.width()*(.5+.36*continuousShift));
            p.fillRect(meter,accent);
            p.setPen(QColor(220,225,232));p.drawText(area.adjusted(0,h*.50,0,0),Qt::AlignCenter,QString::number(continuousShift*6,'f',1)+" dB");
        } else if(name.contains("jog") || name.contains("shuttle") || name.contains("scroll") ||
                  name.contains("clip") || name.contains("roll") || name.contains("trim") || name.contains("zoom") || name.contains("split")) {
            const double x=area.left()+w*.10,y=area.top()+h*.30,tw=w*.80;
            p.setPen(QPen(muted,1));for(int i=0;i<=12;++i){const auto tick=x+tw*i/12;p.drawLine(QPointF(tick,y-h*.12),QPointF(tick,y-h*.05));}
            const bool move=name.contains("drag") || name.contains("move");
            const bool trim=name.contains("trim") || name.contains("roll");
            const bool zoom=name.contains("zoom");
            const double delta=(move || trim?continuousShift:shift)*tw*.10;
            for(int i=0;i<3;++i){
                if(move && i==1)continue;
                QRectF clip(x+i*tw/3,y,tw/3-3,h*.29);
                if(trim && i==1)clip.setRight(clip.right()+delta);
                if(trim && i==2)clip.setLeft(clip.left()+delta);
                if(zoom) {clip.setWidth(clip.width()*(1+.22*shift));clip.translate((i-1)*delta,0);}
                p.setPen(Qt::NoPen);p.setBrush(i==1?accent:QColor(74,99,126));p.drawRoundedRect(clip,3,3);
            }
            if(move) {
                // The selected clip wraps outside the illustrated track. Its
                // signed phase follows delivered increments continuously.
                const double clipWidth=tw/3-3,period=tw+clipWidth;
                const double travel=phase/6.283185307179586*tw+tw/3+clipWidth;
                const double wrapped=std::fmod(std::fmod(travel,period)+period,period);
                p.save();p.setClipRect(QRectF(x,y,tw,h*.29),Qt::IntersectClip);
                p.setPen(Qt::NoPen);p.setBrush(accent);
                p.drawRoundedRect(QRectF(x+wrapped-clipWidth,y,clipWidth,h*.29),3,3);
                p.restore();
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
private:
    static void drawSelection(QPainter &p,const QRectF &area,int direction,double progress) {
        const double unit=area.width()*.44;
        const double row=std::min(area.height()*.18,area.width()*.13);
        const auto center=area.center();
        const auto clip=[&](int track,double start,double end) {
            const double x=center.x()+unit*start;
            const double y=center.y()+row*track;
            const QRectF bounds(x+1,y-row*.39,(end-start)*unit-2,row*.78);
            const double distance=direction>0?start:-end;
            const double intensity=distance<0?0.:std::clamp((progress-distance*.8)*5.,0.,1.);
            const QColor base=track==1?QColor(42,103,87):QColor(57,87,116);
            const QColor active=track==1?QColor(80,203,155):QColor(87,176,232);
            p.setPen(Qt::NoPen);
            p.setBrush(base);
            p.drawRoundedRect(bounds,3,3);
            if(intensity<=0)return;
            p.save();
            p.setOpacity(intensity);
            p.setPen(QPen(QColor(255,211,122),1.5));
            p.setBrush(active);
            p.drawRoundedRect(bounds,3,3);
            p.restore();
        };
        for(int side:{-1,1}) {
            const auto segment=[&](int track,double a,double b) {
                if(side<0)clip(track,-b,-a);
                else clip(track,a,b);
            };
            segment(-1,.22,.56);
            segment(-1,.66,1.);
            segment(0,0,.34);
            segment(0,.34,.73);
            segment(0,.73,1.);
            segment(1,0,.49);
            segment(1,.49,1.);
        }
        const auto top=center-QPointF(0,row*1.65);
        p.setPen(QPen(QColor(246,72,61),2));
        p.drawLine(top,center+QPointF(0,row*1.6));
        p.setBrush(QColor(246,72,61));
        const QPointF handle[]{top+QPointF(-5,-6),top+QPointF(5,-6),top+QPointF(5,-2),top,top+QPointF(-5,-2)};
        p.drawPolygon(handle,5);
    }
};
}
