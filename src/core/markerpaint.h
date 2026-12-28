// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetpaint.h"
#include "markerline.h"
#include <QPainterPath>
#include <QRegion>

namespace Unbound {
// The span retains its unclipped coordinates for gradient sampling.
// Only actual visible boundaries receive a stroke.
struct MarkerSpan {
    QRectF head, duration, visible;
    qreal handleWidth() const {
        return qMin(duration.height()*.5,duration.width()*.25);
    }
    QRectF handle(int side) const {
        const auto width=handleWidth();
        const auto x=side?duration.right():duration.left()-width;
        return {x,duration.top(),width,duration.height()};
    }
    QRectF tintBasis(const QRect &tracks) const {
        return {duration.left(),qreal(tracks.top()),duration.width(),qreal(tracks.height())};
    }
    QRectF tintBounds(const QRect &tracks) const {
        return QRectF(visible.left(),tracks.top(),visible.width(),tracks.height()).intersected(tracks);
    }
    template<class Draw>
    void strokes(const QRect &tracks,MarkerLine line,Draw draw) const {
        if(!line.visible || tracks.isEmpty())return;
        const auto stroke=[&](qreal x,int end) {
            const QRect rect(qRound(x-line.thickness*.5),tracks.top(),line.thickness,tracks.height());
            if(tracks.intersects(rect))draw(rect,end);
        };
        if(duration.isEmpty()) {
            if(!head.isEmpty())stroke(head.center().x(),-1);
            return;
        }
        if(visible.isEmpty())return;
        if(visible.left()<=duration.left()+.5)stroke(duration.left(),0);
        if(visible.right()>=duration.right()-.5)stroke(duration.right(),1);
    }
};

class MarkerPaint {
public:
    void tint(QPainter &p,const ColorPreset &preset,const MarkerSpan &span,const QRect &tracks,
              int opacity,const QRegion &occluded) {
        const auto bounds=span.tintBounds(tracks);
        if(bounds.isEmpty() || opacity<=0)return;
        p.save();
        p.setClipRegion(QRegion(bounds.toAlignedRect()).subtracted(occluded),Qt::IntersectClip);
        p.setOpacity(p.opacity()*opacity/100.);
        paint.fill(p,bounds,preset,span.tintBasis(tracks),false);
        p.restore();
    }
    void strokes(QPainter &p,const ColorPreset &preset,const MarkerSpan &span,const QRect &tracks,
                 MarkerLine line,const QRegion &occluded) {
        p.save();
        p.setClipRegion(QRegion(tracks).subtracted(occluded),Qt::IntersectClip);
        span.strokes(tracks,line,[&](const QRect &rect,int end){
            const QRectF stem=rect;
            const qreal x=stem.left();
            p.save();
            if(line.style!=MarkerLine::Solid) {
                QPainterPath segments;
                const qreal length=line.thickness*(line.style==MarkerLine::Dashed?4:1);
                const qreal gap=line.thickness*2;
                for(qreal y=stem.top();y<stem.bottom();y+=length+gap) {
                    const QRectF segment(x,y,line.thickness,qMin(length,stem.bottom()-y));
                    if(line.style==MarkerLine::Dotted)segments.addEllipse(segment);
                    else segments.addRect(segment);
                }
                p.setRenderHint(QPainter::Antialiasing);
                p.setClipPath(segments,Qt::IntersectClip);
            }
            if(preset.stops.isEmpty())p.fillRect(stem,preset.color);
            else if(end>=0) {
                // Sample the same gradient as the tint at the actual boundary.
                // Reversed and diagonal gradients can differ from stop order.
                auto brush=paint.brush(preset,span.tintBasis(tracks));
                const auto edge=end?span.duration.right():span.duration.left();
                brush.setTransform(QTransform::fromTranslate(stem.center().x()-edge,0));
                p.fillRect(stem,brush);
            } else {
                auto stroke=preset;
                stroke.angle=180;
                paint.fill(p,stem,stroke,span.head.united(stem),false);
            }
            p.restore();
        });
        p.restore();
    }
    void glyph(QPainter &p,const ColorPreset &preset,const MarkerSpan &span,bool textures) {
        const auto head=span.head;
        const auto duration=span.duration;
        const auto visibleDuration=span.visible;
        const auto basis=duration.isEmpty()?head:duration;
        p.save();
        if(!visibleDuration.isEmpty()) {
            // The two native handles extend outwards from the time range.
            // Their inner edges meet the tint and the vertical strokes.
            const auto margin=duration.height()*.17;
            const auto band=duration.adjusted(0,margin,0,-margin).intersected(visibleDuration);
            p.save();
            p.setClipRect(band,Qt::IntersectClip);
            p.setOpacity(p.opacity()*.55);
            paint.fill(p,band,preset,basis,textures);
            p.restore();
            for(int side=0;side<2;++side) {
                const qreal x=side?duration.right():duration.left();
                if(x<visibleDuration.left()-.5 || x>visibleDuration.right()+.5)continue;
                const auto bounds=span.handle(side);
                const auto cap=handleShape(bounds,side);
                p.save();
                p.setRenderHint(QPainter::Antialiasing);
                p.setClipPath(cap,Qt::IntersectClip);
                p.fillRect(bounds,paint.brush(preset,basis));
                p.restore();
            }
            p.restore();
            return;
        }
        if(head.isEmpty()){p.restore();return;}
        // Leave the native border visible and preserve the pointed marker tip.
        const QRectF body=head.adjusted(1,1,-1,-1);
        const auto shape=pointShape(body);
        p.setRenderHint(QPainter::Antialiasing);
        p.setClipPath(shape,Qt::IntersectClip);
        paint.fill(p,body,preset,basis,textures);
        p.restore();
    }
    static void highlight(QPainter &p,const MarkerSpan &span) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(Qt::white,1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        if(span.duration.isEmpty()) {
            if(!span.head.isEmpty())p.drawPath(pointShape(span.head.adjusted(1,1,-1,-1)));
        } else if(!span.visible.isEmpty()) {
            for(int side=0;side<2;++side) {
                const auto x=side?span.duration.right():span.duration.left();
                if(x<span.visible.left()-.5 || x>span.visible.right()+.5)continue;
                p.drawPath(handleShape(span.handle(side).adjusted(1,1,-1,-1),side));
            }
        }
        p.restore();
    }
private:
    static QPainterPath pointShape(const QRectF &body) {
        QPainterPath shape;
        shape.moveTo(body.topLeft());
        shape.lineTo(body.topRight());
        shape.lineTo(body.right(),body.top()+body.height()*.72);
        shape.lineTo(body.center().x(),body.bottom());
        shape.lineTo(body.left(),body.top()+body.height()*.72);
        shape.closeSubpath();
        return shape;
    }
    static QPainterPath handleShape(const QRectF &bounds,int side) {
        const auto outer=side?bounds.right():bounds.left();
        const auto inner=side?bounds.left():bounds.right();
        QPainterPath cap;
        cap.moveTo(outer,bounds.top());
        cap.lineTo(inner,bounds.top());
        cap.lineTo(inner,bounds.bottom());
        cap.lineTo(outer,bounds.top()+bounds.height()*.72);
        cap.closeSubpath();
        return cap;
    }
    ColorPresetPaint paint;
};
}
