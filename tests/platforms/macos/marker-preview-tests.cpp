// SPDX-License-Identifier: MIT
#include "../../../src/core/markerhover.h"
#include "../../../src/core/markerboxsession.h"
#include "../../../src/core/timelineinputrouter.h"
#include <QTemporaryDir>
#include <QScrollBar>
#include <QWindow>
#include <cassert>
#include <cstdio>

using namespace Unbound;

static void checkTintBehindAnnotations(QWidget &surface,MarkerPaintLayer &layer,
                                       MarkerBoxSession &session,const MarkerPresentation &frame) {
    const auto &range=frame.markers.last();
    MarkerFrameAxis axis;
    axis.observe(range.anchor.frame,240,101,200);
    session.present(&surface,range.anchor.timeline,frame.tracks,axis);
    auto *box=session.open(range.anchor,{range.text,{}},layer.accent(range));
    assert(box && box->isVisible());
    const QPoint sample=box->geometry().center();
    assert(layer.mask().contains(sample));
    const auto pixel=[&] {
        QImage image(1,1,QImage::Format_ARGB32_Premultiplied);
        surface.render(&image,{},QRegion(QRect(sample,QSize(1,1))));
        return image.pixelColor(0,0);
    };
    const auto expected=pixel();
    layer.present({});
    assert(layer.isHidden() && pixel()==expected);
    layer.present(frame);
    assert(layer.isVisible() && pixel()==expected);
    auto tintOnly=frame;
    tintOnly.markers={range};
    tintOnly.markers.first().text={};
    layer.present(tintOnly);
    layer.movePlayhead(frame.tracks);
    assert(layer.isHidden());
    layer.movePlayhead({});
    assert(layer.isVisible() && pixel()==expected);
    session.remove(range.anchor.frame);
    assert(pixel()!=expected);
}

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
    MarkerBoxSession session(temp.filePath("fields.json"));
    MarkerHover hover(layer,session);
    MarkerPresentation frame;
    frame.tracks=QRect(80,35,820,440);
    MarkerProjection point{{"timeline",{},1},QRectF(105,4,14,16),"Blue"};
    const QString note=QString(160,'X')+"\nSecond line";
    point.text=MarkerText::fromTooltip("00:00:14:07\nMarker 1\n"+note);
    auto range=MarkerProjection::fromBounds({"timeline",{},2},"Red",QRectF(240,2,500,18),QRect(240,2,500,18),1.);
    range.text=MarkerText::fromTooltip("00:00:18:00<br>Pickup<br>Look &amp; listen");
    assert(range.text.combined()=="Pickup / Look & listen");
    assert(MarkerText::fromTooltip("00:00:00:00\n\nNotes").combined()=="Notes");
    assert(MarkerText::fromTooltip("00:00:00:00\nTitle").combined()=="Title");
    assert(MarkerText::fromTooltip("Clip tooltip")==MarkerText{});
    frame.markers={point,range};
    layer.present(frame);
    auto narrow=range;
    narrow.duration=narrow.visibleDuration=QRectF(230,4,120,14);
    assert(narrow.labelBounds()==QRectF(232,5,116,12));
    narrow.visibleDuration=QRectF(280,4,70,14);
    assert(narrow.labelBounds()==QRectF(280,5,68,12));
    const auto band=range.labelBounds().toAlignedRect();
    assert(layer.mask().contains(band.center()));
    assert(!layer.mask().contains(QPoint(241,10)) && !layer.mask().contains(QPoint(738,10)));
    QImage output(layer.size(),QImage::Format_ARGB32_Premultiplied);
    output.fill(Qt::transparent);
    layer.render(&output,band.topLeft(),layer.mask(),QWidget::DrawChildren);
    int bright=0;
    for(int y=band.top();y<=band.bottom();++y)
        for(int x=band.left();x<band.right();++x)
            if(output.pixelColor(x,y).red()>200)++bright;
    assert(bright>10);
    MarkerLineOverrides tint;
    tint.visible=false;
    tint.tint=true;
    tint.opacity=60;
    assert(store.overrideLine(range.anchor,tint,range.native));
    layer.present(frame,true);
    checkTintBehindAnnotations(surface,layer,session,frame);
    assert(store.overrideLine(range.anchor,{}));
    layer.present(frame,true);
    const auto help=[&](QPoint at) {
        assert(layer.markerAt(surface.mapToGlobal(at)));
        QHelpEvent event(QEvent::ToolTip,at,surface.mapToGlobal(at));
        QApplication::sendEvent(&surface,&event);
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        MarkerBox *top=nullptr;
        for(auto *box:surface.findChildren<MarkerBox *>("openGateMarkerBox"))
            if(box->isVisible())top=box;
        assert(top);
        return top;
    };
    auto *box=help({110,10});
    assert(box->geometry().topLeft()==QPoint(105,20));
    auto *text=box->findChild<QTextEdit *>("openGateMarkerNotes");
    assert(box->findChild<QLineEdit *>("openGateMarkerTime")->text()=="00:00:14:07");
    assert(text->toPlainText()==note);
    assert(box->findChild<QLineEdit *>("openGateMarkerName")->text()=="Marker 1");
    assert(box->height()>box->fontMetrics().height()*4);
    assert(text->verticalScrollBar()->maximum()==0);
    const auto first=box->geometry();
    // Redrawing the point while crossing its head must preserve this widget.
    frame.markers[0].head.translate(16,0);
    layer.present(frame);
    hover.refresh();
    assert(box->isVisible() && box->geometry()==first);
    frame.markers[0]=point;
    layer.present(frame);
    hover.refresh();
    assert(help({118,12})->geometry()==first);
    box=help({410,10});
    assert(box->geometry().topLeft()==QPoint(410,20));
    assert(box->findChild<QTextEdit *>("openGateMarkerNotes")->toPlainText()=="Look & listen");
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
    box=help({850,10});
    assert(box->geometry().topLeft()==QPoint(530,20));
    assert(box->geometry().bottom()==frame.tracks.bottom());
    assert(box->findChild<QTextEdit *>("openGateMarkerNotes")->verticalScrollBar()->maximum()>0);
    frame.markers[0].text.notes="Changed";
    layer.present(frame);
    hover.refresh();
    assert(box->isVisible());
    assert(box->findChild<QTextEdit *>("openGateMarkerNotes")->toPlainText()=="Changed");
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
    int forwarded=0;
    router.beforePointer=[&](const QMouseEvent &,QPointF){++forwarded;};
    auto *item=scene.addRect(50,2,10,8);
    item->setToolTip("00:00:14:07\nScene marker\nNative help");
    point.text={};
    frame.markers={point};
    layer.present(frame);
    // A reused tooltip can receive paint first, before a new Show event.
    QMouseEvent approach(QEvent::MouseMove,{110,10},surface.mapToGlobal({110,10}),
                         Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(&surface,&approach);
    struct Tooltip : QLabel {
        Tooltip():QLabel(nullptr,Qt::ToolTip){}
        bool event(QEvent *event) override {
            return event->type()==QEvent::Paint?false:QLabel::event(event);
        }
    } reused;
    reused.setText(item->toolTip());
    QPaintEvent firstPaint(reused.rect());
    app.sendEvent(&reused,&firstPaint);
    assert(reused.windowOpacity()==0);
    QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
    app.processEvents();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    assert(reused.windowOpacity()==1);
    auto *fromPaint=surface.findChild<MarkerBox *>("openGateMarkerBox");
    assert(fromPaint && fromPaint->isVisible());
    surface.hide();
    surface.show();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    layer.present(frame,true);
    QHelpEvent nativeHelp(QEvent::ToolTip,{110,10},surface.mapToGlobal({110,10}));
    QApplication::sendEvent(&surface,&nativeHelp);
    QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
    app.processEvents();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    box=surface.findChild<MarkerBox *>("openGateMarkerBox");
    assert(box && box->findChild<QTextEdit *>("openGateMarkerNotes")->toPlainText()=="Native help");
    assert(!QToolTip::isVisible());
    point.text=MarkerText::fromTooltip("00:00:14:07\nScene marker\nNative help");
    frame.markers={point};
    layer.present(frame);
    hover.refresh();
    MarkerFrameAxis axis;
    axis.observe(1,112,101,200);
    session.present(&surface,"timeline",frame.tracks,axis);
    MarkerBox *pinned=nullptr;
    hover.grabbed=[&](const MarkerProjection &marker,MarkerBox *current){
        assert(marker.anchor.key()==point.anchor.key() && marker.text.time=="00:00:14:07");
        pinned=session.open(marker.anchor,{marker.text,{}},layer.accent(marker),current->mapToGlobal({}),current);
        pinned->setPaint(layer.boxPaint(marker));
    };
    QMouseEvent away(QEvent::MouseMove,{740,220},Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    app.sendEvent(&surface,&away);
    box=help({110,10});
    const auto origin=box->mapToGlobal({});
    QMouseEvent cross(QEvent::MouseMove,{110,21},Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(&surface,&cross);
    QEventLoop crossing;
    QTimer::singleShot(220,&crossing,&QEventLoop::quit);
    crossing.exec();
    assert(box->isVisible() && session.empty());
    QEvent enter(QEvent::Enter);
    app.sendEvent(box,&enter);
    QTimer::singleShot(280,&crossing,&QEventLoop::quit);
    crossing.exec();
    assert(box->isVisible() && session.empty());
    const auto before=box->grab().toImage();
    auto *handle=box->findChild<QLabel *>("openGateMarkerBoxHandle");
    const auto header=handle->geometry();
    QWindow window;
    const auto windowPress=[&](QPoint global) {
        QMouseEvent press(QEvent::MouseButtonPress,window.mapFromGlobal(global),global,
                          Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        app.sendEvent(&window,&press);
        assert(box->isVisible() && session.empty());
    };
    // The first press is on the preview itself, before any menu or pin click.
    const auto headerPoint=handle->mapToGlobal(handle->rect().center());
    const auto headerStart=surface.mapFromGlobal(headerPoint);
    const QPoint travel(380,90);
    forwarded=0;
    // A forwarded native screen position must not override the visible hit.
    QMouseEvent headerDown(QEvent::MouseButtonPress,headerStart,headerPoint+QPoint(400,0),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent headerMove(QEvent::MouseMove,headerStart+travel,headerPoint+travel,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent headerUp(QEvent::MouseButtonRelease,headerStart+travel,headerPoint+travel,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    windowPress(headerPoint);
    app.sendEvent(&surface,&headerDown);
    assert(pinned==box && session.count()==1 && forwarded==0);
    app.sendEvent(&surface,&headerMove);
    assert(box->mapToGlobal({})==origin+travel && forwarded==0);
    app.sendEvent(&surface,&headerUp);
    assert(forwarded==0 && box->isVisible());
    session.remove(point.anchor.frame);
    box=help({110,10});
    handle=box->findChild<QLabel *>("openGateMarkerBoxHandle");
    auto *grab=box->findChild<QTextEdit *>("openGateMarkerNotes")->viewport();
    const auto hit=grab->mapToGlobal({5,5});
    const QPoint delta(90,70);
    const auto start=surface.mapFromGlobal(hit);
    QMouseEvent down(QEvent::MouseButtonPress,start,hit,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent move(QEvent::MouseMove,start+delta,hit+delta,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent up(QEvent::MouseButtonRelease,start+delta,hit+delta,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    windowPress(hit);
    app.sendEvent(&surface,&down);
    assert(pinned==box && box->isVisible() && handle->geometry()==header);
    app.sendEvent(&surface,&move);
    QToolTip::showText(origin,"00:00:14:07\nScene marker\nNative help");
    app.processEvents();
    assert(box->isVisible() && !QToolTip::isVisible());
    hover.refresh();
    app.sendEvent(&surface,&up);
    assert(box->isVisible() && handle->geometry()==header);
    const auto after=box->grab().toImage();
    const auto ratio=before.devicePixelRatio();
    const auto bodyArea=QRect(qRound(header.x()*ratio),0,before.width()-qRound(header.x()*ratio),before.height());
    assert(before.copy(bodyArea)==after.copy(bodyArea));
    assert(pinned && pinned->isVisible() && pinned->pos()==QPoint(196,90));
    QHelpEvent overPinned(QEvent::ToolTip,{110,10},surface.mapToGlobal({110,10}));
    assert(app.sendEvent(&surface,&overPinned));
    app.processEvents();
    assert(!QToolTip::isVisible() && pinned->isVisible());
    assert(surface.findChildren<MarkerBox *>("openGateMarkerBox").count()==1);
    axis.x+=32;
    session.present(&surface,"timeline",frame.tracks,axis);
    assert(pinned->pos()==QPoint(228,90));
    // Keep the marker visible but move the authored pin out of view.
    const auto savedPin=session.layout(point.anchor.frame);
    auto distant=axis;
    distant.step=30;
    session.present(&surface,"timeline",frame.tracks,distant);
    assert(!pinned->isVisible());
    QPointer<MarkerBox> preview=help({110,10});
    assert(preview && preview!=pinned && preview->isVisible());
    const auto unchanged=[&]{
        const auto current=session.layout(point.anchor.frame);
        assert(current && current->frame==savedPin->frame && current->position==savedPin->position &&
               current->placement==savedPin->placement && current->size==savedPin->size &&
               session.count()==1 && session.boxAt(point.anchor.frame)==pinned && !pinned->isVisible());
    };
    unchanged();
    Tooltip tooltip;
    tooltip.setText("00:00:14:07\nScene marker\nNative help");
    QPaintEvent repaint(tooltip.rect());
    assert(app.sendEvent(&tooltip,&repaint));
    assert(tooltip.windowOpacity()==0);
    tooltip.clear();
    assert(app.sendEvent(&tooltip,&repaint));
    tooltip.setText("Clip tooltip");
    assert(!app.sendEvent(&tooltip,&repaint));
    assert(tooltip.windowOpacity()==1);
    const auto previewEdge=[&](QEvent::Type type,QPoint offset) {
        const auto at=surface.mapFromGlobal(preview->findChild<QLabel *>("openGateMarkerBoxHandle")->mapToGlobal({5,10}));
        const auto pos=at+offset;
        const auto button=type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton;
        const auto buttons=type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton;
        QMouseEvent event(type,pos,surface.mapToGlobal(pos),button,buttons,Qt::NoModifier);
        app.sendEvent(&surface,&event);
    };
    previewEdge(QEvent::MouseButtonPress,{});
    previewEdge(QEvent::MouseButtonRelease,{});
    unchanged();
    QMouseEvent leavePreview(QEvent::MouseMove,{780,410},Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(&surface,&leavePreview);
    QTimer::singleShot(550,&crossing,&QEventLoop::quit);
    crossing.exec();
    assert(!preview || !preview->isVisible());
    unchanged();
    preview=help({110,10});
    previewEdge(QEvent::MouseButtonPress,{});
    unchanged();
    const auto hitPosition=preview->findChild<QLabel *>("openGateMarkerBoxHandle")->mapTo(&surface,{5,10});
    const auto to=QPoint(260,120);
    previewEdge(QEvent::MouseMove,to);
    unchanged();
    QMouseEvent recovered(QEvent::MouseButtonRelease,hitPosition+to,surface.mapToGlobal(hitPosition+to),
                          Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(&surface,&recovered);
    assert(!preview->isVisible() && pinned->isVisible() && session.count()==1);
    assert(session.boxAt(point.anchor.frame)==pinned && session.layout(point.anchor.frame)->frame!=savedPin->frame);
    assert(session.layout(point.anchor.frame)->size==savedPin->size && pinned->y()==140);
    session.present(&surface,"timeline",frame.tracks,axis);
    MarkerAnchor edited;
    session.edit=[&](MarkerAnchor owner){edited=owner;};
    auto *body=pinned->findChild<QTextEdit *>("openGateMarkerNotes");
    QMouseEvent edit(QEvent::MouseButtonDblClick,{5,5},body->mapToGlobal({5,5}),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    app.sendEvent(body->viewport(),&edit);
    assert(edited.key()==point.anchor.key());
    session.remove(point.anchor.frame);
    assert(session.empty() && !pinned->isVisible());
    box=help({110,10});
    // An ignored child event bubbles through the box. It must never
    // be forwarded again or start a selection on the timeline.
    auto *padding=new QWidget(box);
    padding->setGeometry(0,0,7,5);
    padding->show();
    const auto pad=padding->mapToGlobal({2,2});
    QMouseEvent padPress(QEvent::MouseButtonPress,surface.mapFromGlobal(pad),pad,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent padRelease(QEvent::MouseButtonRelease,surface.mapFromGlobal(pad),pad,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    // Repeated ignored presses must not bounce between the child and the
    // box, even when the native input router is installed on the surface.
    forwarded=0;
    for(int i=0;i<128;++i) {
        app.sendEvent(&surface,&padPress);
        app.sendEvent(&surface,&padRelease);
    }
    assert(forwarded==0);
    assert(pinned==box && box->isVisible() && session.count()==1);
    delete padding;
    session.remove(point.anchor.frame);
    // A click through the actual preview is also a direct entry point.
    box=help({110,10});
    auto *clock=box->findChildren<MarkerBoxControl *>().at(1);
    const auto clickAt=clock->mapToGlobal({5,5});
    const auto localClick=surface.mapFromGlobal(clickAt);
    QMouseEvent click(QEvent::MouseButtonPress,localClick,clickAt,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent lift(QEvent::MouseButtonRelease,localClick,clickAt,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    assert(clock && clock->isVisible() && !clock->isChecked());
    windowPress(clickAt);
    app.sendEvent(&surface,&click);
    app.sendEvent(&surface,&lift);
    assert(session.count()==1 && pinned==box && box->isVisible() && clock->isChecked());
    assert(pinned->findChild<QLineEdit *>("openGateMarkerTime")->text()=="00:00:14:07");
    session.remove(point.anchor.frame);
    box=help({110,10});
    QPointer<MarkerBox> transient=box;
    windowPress(surface.mapToGlobal({780,410}));
    const auto outside=surface.mapToGlobal({780,410});
    QMouseEvent outsidePress(QEvent::MouseButtonPress,{780,410},outside,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent outsideLift(QEvent::MouseButtonRelease,{780,410},outside,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    forwarded=0;
    app.sendEvent(&surface,&outsidePress);
    app.sendEvent(&surface,&outsideLift);
    assert(forwarded==2);
    const QPoint below(130,52);
    const auto belowGlobal=surface.mapToGlobal(below);
    QMouseEvent belowDown(QEvent::MouseButtonPress,below,belowGlobal,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent belowUp(QEvent::MouseButtonRelease,below,belowGlobal,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QMouseEvent overMarker(QEvent::MouseMove,{110,10},surface.mapToGlobal({110,10}),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(&surface,&overMarker);
    assert(!MarkerBoxInput::hit(&surface,below));
    forwarded=0;
    app.sendEvent(&surface,&belowDown);
    app.sendEvent(&surface,&belowUp);
    assert(forwarded==2 && session.empty());
    app.sendEvent(&surface,&overMarker);
    QTimer::singleShot(260,&crossing,&QEventLoop::quit);
    crossing.exec();
    auto *hitChild=MarkerBoxInput::hit(&surface,below);
    assert(hitChild);
    box=nullptr;
    for(auto *parent=hitChild;parent && !box;parent=parent->parentWidget())
        box=dynamic_cast<MarkerBox *>(parent);
    assert(box && box->isVisible());
    forwarded=0;
    windowPress(belowGlobal);
    app.sendEvent(&surface,&belowDown);
    app.sendEvent(&surface,&belowUp);
    assert(forwarded==0 && session.count()==1);
    session.remove(point.anchor.frame);
    assert(!transient || !transient->isVisible());
    box=help({110,10});
    transient=box;
    QMouseEvent leave(QEvent::MouseMove,{780,410},Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(&surface,&leave);
    QTimer::singleShot(560,&crossing,&QEventLoop::quit);
    crossing.exec();
    assert(session.empty() && (!transient || !transient->isVisible()));
    // The first press is on the resize grip, with no prior header grab.
    box=help({110,10});
    auto *grip=box->findChild<QWidget *>("openGateMarkerBoxSize");
    assert(grip && grip->isVisible() && session.empty());
    const auto corner=grip->mapToGlobal(grip->rect().center());
    const auto initial=box->size();
    const QPoint growth(54,36);
    const auto end=corner+growth;
    QMouseEvent resizeDown(QEvent::MouseButtonPress,surface.mapFromGlobal(corner),corner,
                           Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent resizeMove(QEvent::MouseMove,surface.mapFromGlobal(end),end,
                           Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent resizeUp(QEvent::MouseButtonRelease,surface.mapFromGlobal(end),end,
                         Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    forwarded=0;
    windowPress(corner);
    app.sendEvent(&surface,&resizeDown);
    assert(session.boxAt(point.anchor.frame)==box && session.count()==1);
    const auto saved=session.layout(point.anchor.frame);
    assert(saved && saved->frame==0);
    app.sendEvent(&surface,&resizeMove);
    app.sendEvent(&surface,&resizeUp);
    assert(forwarded==0);
    app.sendEvent(&surface,&leave);
    const auto expected=initial+QSize(growth.x(),growth.y());
    assert(box->isVisible() && box->size()==expected && box->fullSize()==expected);
    session.clear();
    session.present(&surface,"timeline",frame.tracks,axis);
    assert(session.savedFrames().contains(point.anchor.frame));
    box=session.open(point.anchor,{point.text,{}},layer.accent(point));
    assert(box && box->isVisible() && box->size()==expected && box->fullSize()==expected);
    session.remove(point.anchor.frame);
    range=MarkerProjection::fromBounds({"timeline",{},2},"Red",QRectF(240,2,500,18),QRect(240,2,500,18),1.);
    range.text=MarkerText::fromTooltip("00:00:18:00\nPickup\nLook & listen");
    frame.markers={range};
    layer.present(frame);
    auto *savedRange=session.open(range.anchor,{range.text,{}},layer.accent(range),surface.mapToGlobal({510,250}));
    const auto pin=session.layout(range.anchor.frame);
    assert(savedRange && savedRange->isVisible() && pin);
    const auto savedPosition=savedRange->pos();
    preview=help({320,10});
    assert(preview!=savedRange && preview->text()==range.text && savedRange->pos()==savedPosition);
    QToolTip::showText(surface.mapToGlobal({320,10}),"00:00:18:00\nPickup\nLook & listen");
    app.processEvents();
    assert(!QToolTip::isVisible() && preview->isVisible() && savedRange->pos()==savedPosition);
    app.sendEvent(&surface,&leavePreview);
    QTimer::singleShot(550,&crossing,&QEventLoop::quit);
    crossing.exec();
    assert((!preview || !preview->isVisible()) && savedRange->isVisible() && savedRange->pos()==savedPosition &&
           session.layout(range.anchor.frame)->frame==pin->frame);
    std::puts("PASS: point and range recovery previews preserve pins until drop, suppress native marker help and preserve unrelated tooltips.");
    std::puts("PASS: direct hover resize, same widget, no timeline clicks and restored size.");
    std::puts("Marker preview passed: stock band, handles, point, range, wrapped notes, drag, clipped range and scroll.");
}
