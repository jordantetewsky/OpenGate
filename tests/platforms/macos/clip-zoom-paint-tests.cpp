// SPDX-License-Identifier: MIT
#include "../../../src/core/timelineclipcolorpaint.h"
#include <QApplication>
#include <QGraphicsView>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;
namespace {
class Clip : public QGraphicsObject {
public:
    QRectF boundingRect() const override {return bounds;}
    void setWidth(double width) {
        prepareGeometryChange();
        bounds.setWidth(width);
    }
    void paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *) override {}
private:
    QRectF bounds{0,0,80,26};
};
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir tmp;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",tmp.path().toUtf8());
    QGraphicsScene scene(0,0,256,80);
    QGraphicsView view(&scene);
    view.setAttribute(Qt::WA_DontShowOnScreen);
    view.resize(320,120);
    view.show();
    Clip clip;
    clip.setPos(20,10);
    scene.addItem(&clip);
    auto *bindings=TimelineClipColorBindings::ensure(&view);
    TimelineClipColorPaint paint;
    const QColor lavender(129,103,134),purple(70,0,80);
    ColorPreset preset;
    preset.id="purple";
    preset.color=purple;
    assert(bindings->apply(&view,&clip,preset));
    const auto render=[&](QRectF body,QColor native,double ratio) {
        QImage image(256*ratio,80*ratio,QImage::Format_ARGB32_Premultiplied);
        image.setDevicePixelRatio(ratio);
        image.fill(Qt::black);
        QPainter out(&image);
        const bool changed=paint.render(&view,&out,[&](QPainter *p) {
            p->fillRect(body,native);
            p->fillRect(QRectF(body.left(),20,body.width(),1),Qt::white);
            p->fillRect(QRectF(body.right(),10,12,26),lavender);
        });
        out.end();
        const int x=qFloor(body.center().x()*ratio);
        if(!changed || image.pixelColor(x,15*ratio)!=purple) {
            std::fprintf(stderr,"Missing preset at width %.3f, DPR %.1f, source %s\n",
                body.width(),ratio,qPrintable(native.name()));
            std::abort();
        }
        assert(image.pixelColor(x,20*ratio)==QColor(Qt::white));
        assert(image.pixelColor(qCeil(body.right()*ratio)+1,15*ratio)==lavender);
    };
    for(double ratio:{1.,2.}) {
        for(double width:{80.,24.,10.,6.,3.,2.,1.,.5}) {
            clip.setWidth(width);
            const auto bounds=clip.sceneBoundingRect();
            if(width*ratio>=1.)render(bounds,lavender,ratio);
            if(width>=3.)render(bounds.adjusted(1,1,-1,-1),QColor(30,130,180),ratio);
        }
    }
    for(const auto &texture:QStringList{"flat","grain"}) {
        preset.texture=texture;
        preset.stops={{"left",Qt::red,0},{"right",Qt::blue,1}};
        assert(bindings->apply(&view,&clip,preset));
        for(double width:{24.,6.,3.,1.,.5}) {
            clip.setWidth(width);
            QImage image(512,160,QImage::Format_ARGB32_Premultiplied);
            image.setDevicePixelRatio(2);
            image.fill(Qt::black);
            QPainter out(&image);
            const auto bounds=clip.sceneBoundingRect();
            const bool changed=paint.render(&view,&out,[&](QPainter *p){p->fillRect(bounds,lavender);});
            out.end();
            assert(changed);
            const auto left=image.pixelColor(40,30),right=image.pixelColor(39+qRound(width*2),30);
            assert(left!=lavender && right!=lavender);
            if(width>=1.)assert(left.red()>right.red() && left.blue()<right.blue());
            assert(image.pixelColor(39,30)==QColor(Qt::black));
            assert(image.pixelColor(40+qRound(width*2),30)==QColor(Qt::black));
        }
    }
    // The capture transform applies to the target and its native drawing alike.
    clip.setWidth(80);
    preset.stops.clear();
    preset.texture="flat";
    assert(bindings->apply(&view,&clip,preset));
    for(double zoom:{1.,.5,.125,.05,.0125,1.}) {
        QImage image(256,80,QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        QPainter out(&image);
        const auto bounds=clip.sceneBoundingRect();
        out.translate(20,0);
        out.scale(zoom,1);
        out.translate(-20,0);
        const bool changed=paint.render(&view,&out,[&](QPainter *p){p->fillRect(bounds,lavender);});
        out.end();
        if(!changed || image.pixelColor(20,15)!=purple) {
            std::fprintf(stderr,"zoom %.3f, changed %d, body %s\n",zoom,changed,qPrintable(image.pixelColor(20,15).name()));
            std::abort();
        }
        assert(image.pixelColor(20+qRound(80*zoom),15)==QColor(Qt::black));
    }
    assert(bindings->apply(&view,&clip,purple));
    clip.setWidth(6);
    render(clip.sceneBoundingRect(),lavender,2.);
    const auto bounds=clip.sceneBoundingRect();
    QVector<ClipFillRegion> regions{{bounds,purple}};
    assert(!clipRegionReplacement(bounds,Qt::gray,regions).isValid());
    assert(!clipRegionReplacement(bounds.adjusted(0,0,0,-8),lavender,regions).isValid());
    regions.append({bounds,Qt::red});
    assert(!clipRegionReplacement(bounds,lavender,regions).isValid());
    std::puts("PASS: zoomed solid, gradient and textured bodies, adjacent colors, waveform ink and ambiguous ownership");
}
