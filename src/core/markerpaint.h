// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetpaint.h"
#include "markerline.h"
#include <QPainterPath>
#include <QRegion>

namespace Unbound {
// Coordinates are in the presentation's logical pixels. A single paint basis
// spans the original head and the full line, including hidden portions.
class MarkerPaint {
public:
    void render(QPainter &p,const ColorPreset &preset,QRectF head,QRectF tracks,
                MarkerLine line,const QRegion &occluded,bool textures,bool paintHead=true) {
        if(head.isEmpty() || !preset.opaque())return;
        const bool show=line.visible && !tracks.isEmpty();
        const QRectF basis=show ? head.united(QRectF(head.left(),tracks.top(),head.width(),tracks.height())) : head;
        p.save();
        if(show) {
            p.save();
            p.setClipRegion(QRegion(tracks.toAlignedRect()).subtracted(occluded),Qt::IntersectClip);
            const qreal x=qRound(head.center().x()-line.thickness*.5);
            const QRectF stem(x,tracks.top(),line.thickness,tracks.height());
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
            else paint.fill(p,stem,preset,basis,false);
            p.restore();
        }
        if(!paintHead){p.restore();return;}
        // Leave the native border visible and preserve the pointed marker tip.
        const QRectF body=head.adjusted(1,1,-1,-1);
        QPainterPath shape;
        shape.moveTo(body.topLeft());
        shape.lineTo(body.topRight());
        shape.lineTo(body.right(),body.top()+body.height()*.72);
        shape.lineTo(body.center().x(),body.bottom());
        shape.lineTo(body.left(),body.top()+body.height()*.72);
        shape.closeSubpath();
        p.setRenderHint(QPainter::Antialiasing);
        p.setClipPath(shape,Qt::IntersectClip);
        paint.fill(p,body,preset,basis,textures);
        p.restore();
    }
private:
    ColorPresetPaint paint;
};
}
