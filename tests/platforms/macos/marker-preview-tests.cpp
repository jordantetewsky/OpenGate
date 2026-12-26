// SPDX-License-Identifier: MIT
#include "../../../src/core/markerhover.h"
#include "../../../src/core/timelineinputrouter.h"
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir temp;
    assert(temp.isValid());
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",temp.filePath("display.json").toUtf8());
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temp.path().toUtf8());
    MarkerPaintStore store(temp.path());
    QWidget surface;
    surface.setAttribute(Qt::WA_DontShowOnScreen);
    surface.setMouseTracking(true);
    surface.resize(900,500);
    surface.show();
    MarkerPaintLayer layer(&surface,store);
    MarkerHover hover(layer);
    MarkerPresentation frame;
    frame.tracks=QRect(80,35,820,440);
    MarkerProjection point{{"timeline",{},1},QRectF(105,4,14,16),"Blue"};
    const QString note=QString(160,'X')+"\nSecond line";
    point.text=MarkerText::fromTooltip("00:00:14:07\nMarker 1\n"+note);
    auto range=MarkerProjection::fromBounds({"timeline",{},2},"Red",QRectF(240,2,500,18),QRect(240,2,500,18),1.);
    range.text=MarkerText::fromTooltip("00:00:18:00<br>Pickup<br>Look &amp; listen");
    assert(range.text.combined()=="Pickup /// Look & listen");
    assert(MarkerText::fromTooltip("00:00:00:00\n\nNotes").combined()=="Notes");
    assert(MarkerText::fromTooltip("00:00:00:00\nTitle").combined()=="Title");
    assert(MarkerText::fromTooltip("Clip tooltip")==MarkerText{});
    frame.markers={point,range};
    layer.present(frame);
    const auto band=range.labelBounds().toAlignedRect();
    assert(layer.mask().contains(band.center()));
    assert(!layer.mask().contains(QPoint(242,10)) && !layer.mask().contains(QPoint(738,10)));
    QImage output(layer.size(),QImage::Format_ARGB32_Premultiplied);
    output.fill(Qt::transparent);
    layer.render(&output,band.topLeft(),layer.mask(),QWidget::DrawChildren);
    int bright=0;
    for(int y=band.top();y<=band.bottom();++y)
        for(int x=band.left();x<band.right();++x)
            if(output.pixelColor(x,y).red()>200)++bright;
    assert(bright>10);
    const auto help=[&](QPoint at) {
        assert(layer.markerAt(surface.mapToGlobal(at)));
        QHelpEvent event(QEvent::ToolTip,at,surface.mapToGlobal(at));
        QApplication::sendEvent(&surface,&event);
        auto *box=surface.findChild<QTextEdit *>("openGateMarkerPreview");
        assert(box && box->isVisible());
        return box;
    };
    auto *box=help({110,10});
    assert(box->geometry().topLeft()==QPoint(105,20));
    assert(box->toPlainText()=="00:00:14:07\nMarker 1 /// "+note);
    assert(box->height()>box->fontMetrics().height()*4);
    assert(box->verticalScrollBar()->maximum()==0);
    const auto first=box->geometry();
    assert(help({118,12})->geometry()==first);
    assert(help({410,10})->geometry().topLeft()==QPoint(410,20));
    assert(box->toPlainText()=="00:00:18:00\nPickup /// Look & listen");
    assert(box->height()<first.height());
    QMouseEvent drag(QEvent::MouseMove,QPointF(410,10),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(&surface,&drag);
    assert(!box->isVisible());
    range=MarkerProjection::fromBounds({"timeline",{},2},"Red",QRectF(-100,4,995,16),QRect(80,4,815,16),0.8);
    range.text=point.text;
    range.text.notes=QString(3000,'X');
    frame.markers={range};
    layer.present(frame);
    assert(range.head.isEmpty() && range.labelBounds().left()==80);
    assert(help({850,10})->geometry().topLeft()==QPoint(530,20));
    assert(box->geometry().bottom()==frame.tracks.bottom());
    assert(box->verticalScrollBar()->maximum()>0);
    frame.markers[0].text.notes="Changed";
    layer.present(frame);
    hover.refresh();
    assert(!box->isVisible());
    assert(help({850,10})->toPlainText().endsWith("Marker 1 /// Changed"));
    frame.markers.clear();
    layer.present(frame);
    hover.refresh();
    assert(!box->isVisible());
    // Exercise the native help route when only the scene's help event
    // supplies the marker text, as on an OpenGate scaled presentation.
    QGraphicsScene scene(0,0,450,250);
    QGraphicsView native(&scene);
    native.setFrameShape(QFrame::NoFrame);
    native.resize(450,250);
    native.setAttribute(Qt::WA_DontShowOnScreen);
    native.show();
    TimelineInputRouter router(&surface,native.viewport(),[](QPointF p){return p/2;},[]{return 2.;});
    auto *item=scene.addRect(50,2,10,8);
    item->setToolTip("00:00:14:07\nScene marker\nNative help");
    point.text={};
    frame.markers={point};
    layer.present(frame);
    QHelpEvent nativeHelp(QEvent::ToolTip,{110,10},surface.mapToGlobal({110,10}));
    QApplication::sendEvent(&surface,&nativeHelp);
    QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
    app.processEvents();
    assert(box->toPlainText()=="00:00:14:07\nScene marker /// Native help");
    assert(!QToolTip::isVisible());
    std::puts("Marker preview passed: stock band, handles, point, range, wrapped notes, drag, clipped range and scroll.");
}
