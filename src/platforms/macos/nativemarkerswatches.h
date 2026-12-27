// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/markerpaintlayer.h"
#include <QGraphicsObject>
#include <QStyleOptionGraphicsItem>
#include <QtMath>

namespace Unbound {
// For a native marker without a readable color tag, sample only the glyph
// interior. Cache by actual item lifetime, not by a reused frame number.
class NativeMarkerSwatches {
public:
    void select(const QString &timeline) {
        if(sequence==timeline)return;
        sequence=timeline;
        samples.clear();
    }
    QColor color(QGraphicsObject &item,QWidget *viewport,qint64 frame) {
        const auto found=samples.constFind(frame);
        if(found!=samples.cend() && found->item==&item)return found->color;
        const auto bounds=item.boundingRect();
        if(bounds.isEmpty() || bounds.height()>128 || bounds.width()>1e6)return {};
        const int side=qBound(1,qCeil(bounds.height()),128);
        QImage image(side,side,QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.translate(-bounds.topLeft());
        QStyleOptionGraphicsItem option;
        option.exposedRect=QRectF(bounds.topLeft(),QSizeF(side,side));
        option.state=QStyle::State_Enabled;
        item.paint(&painter,&option,viewport);
        painter.end();
        const auto result=sample(image);
        samples.insert(frame,{&item,result});
        return result;
    }
    QColor cached(qint64 frame) const {
        auto it=samples.constFind(frame);
        return it==samples.cend()?QColor{}:it->color;
    }
    static QColor sample(const QImage &image) {
        QHash<QRgb,int> counts;
        int best=0;
        QColor result;
        for(int y=image.height()/5;y<image.height()*2/3;++y)
            for(int x=2;x<image.width()*2/3;++x) {
                const auto color=image.pixelColor(x,y);
                if(color.alpha()<200 || color.value()<60 || color.saturation()<15)continue;
                const int count=++counts[color.rgb()];
                if(count>best){result=color;best=count;}
            }
        return best>=3?result:QColor{};
    }
private:
    struct Sample {QPointer<QGraphicsObject> item;QColor color;};
    QString sequence;
    QHash<qint64,Sample> samples;
};
}
