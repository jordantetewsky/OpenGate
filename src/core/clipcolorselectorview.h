// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetpaint.h"
#include "colordisplaysettings.h"
#include <QMouseEvent>
#include <QPainter>
#include <QVariantAnimation>
#include <QWidget>
#include <functional>

namespace Unbound {
// Draw a small, interactive strip of the existing palette's paints. Cursor and
// preview ownership are external; only the strip's presentation is animated.
class ClipColorSelectorView : public QWidget {
public:
    struct Swatch {ColorPreset paint;QString category;};
    explicit ClipColorSelectorView(QWidget *parent):QWidget(parent) {
        setObjectName("openGateClipColorSelector");setFocusPolicy(Qt::NoFocus);
        if (auto display = ColorDisplaySettings::shared())
            display->subscribe(this, [this](bool) { update(); });
        animation.setDuration(85);animation.setEasingCurve(QEasingCurve::OutCubic);
        connect(&animation,&QVariantAnimation::valueChanged,this,[this](const QVariant &v){offset=v.toDouble();update();});
    }
    std::function<void(int)> chosen;
    void setPalette(QVector<Swatch> value,int selected){swatches=std::move(value);index=selected;offset=0;update();}
    void select(int value,int steps) {
        animation.stop();index=value;
        animation.setStartValue(qBound(-3.,offset+steps,3.));animation.setEndValue(0.);animation.start();
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor("#202227"));
        if(swatches.isEmpty() || index<0)return;
        hits.clear();
        const int span=qMax(1,qMin(4,int((width()-90)/124)));
        const double spacing=qMin(62.,(width()-80.)/(2.*span));
        const double center=width()/2.;
        for(int relative=-span;relative<=span;++relative) {
            if(relative < -((swatches.size()-1)/2) || relative > swatches.size()/2)continue;
            const int item=wrapped(index+relative);const auto &swatch=swatches[item];
            const double position=relative+offset;
            const qreal size=std::max(0.72,1.-.055*std::abs(position));
            const QRectF box(center+position*spacing-(57.*size)/2.,38.+std::sin(position*.34)*19.,57.*size,38.*size);
            const bool active=relative==0;
            p.save();p.setOpacity(swatch.paint.opaque()?1.:.35);
            paint.fill(p,box,swatch.paint, {}, ColorDisplaySettings::showTextures());
            p.setPen(QPen(active?QColor("#e9edf4"):QColor("#111317"),active?2.:1.));p.setBrush(Qt::NoBrush);
            p.drawRect(box.adjusted(.5,.5,-.5,-.5));p.restore();
            hits.append({box,item});
        }
        const auto &current=swatches[index];p.setPen(QColor("#9ca2ad"));
        p.drawText(QRect(6,4,width()-12,18),Qt::AlignCenter,current.category);
        p.setPen(QColor("#e5e8ef"));p.drawText(QRect(6,height()-42,width()-12,20),Qt::AlignCenter,current.paint.name);
        p.setPen(QColor("#9ca2ad"));p.drawText(QRect(6,height()-22,width()-12,18),Qt::AlignCenter,
            current.paint.opaque()?QStringLiteral("← / → Browse    ↓ Apply    ↑ Cancel"):QStringLiteral("This paint is unavailable for native clips"));
        p.setPen(QColor("#4b4e54"));p.drawRect(rect().adjusted(0,0,-1,-1));
    }
    void mousePressEvent(QMouseEvent *event) override {
        if(event->button()!=Qt::LeftButton)return;
        for(const auto &hit:hits)if(hit.first.contains(event->localPos())){if(chosen)chosen(hit.second);event->accept();return;}
        event->accept();
    }
private:
    QVector<Swatch> swatches;
    QVector<QPair<QRectF,int>> hits;
    ColorPresetPaint paint;
    QVariantAnimation animation;
    int index=-1;double offset=0.;
    int wrapped(int value)const{return (value%swatches.size()+swatches.size())%swatches.size();}
};
}
