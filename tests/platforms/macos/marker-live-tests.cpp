// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/nativeeditmarkertext.h"
#include "../../../src/platforms/macos/nativemarkerboxes.h"
#include "../../../src/platforms/macos/nativemarkerboxedit.h"
#include "../../../src/platforms/macos/nativeeditmenutrigger.h"
#include <QStandardItemModel>
#include "../../../src/platforms/macos/nativeeditmarkerprojection.h"
#include "../../../src/platforms/macos/nativeeditmarkerplacement.h"
#include "../../../src/platforms/macos/nativerulermarkerselection.h"
#include "../../../src/platforms/macos/nativerulermarkerdrag.h"
#include "../../../src/core/timelineinputrouter.h"
#include "../../../src/platforms/macos/nativefairlightmarkerprojection.h"
#include "../../../src/platforms/macos/nativemarkerdialog.h"
#include "../../../src/core/markerhover.h"
#include "../../../src/core/markermove.h"
#include "timelineplayheadfixture.h"
#include <QTemporaryDir>
#include <QLineEdit>
#include <QPushButton>
#include <cassert>
#include <cstdio>

using namespace Unbound;

static void nativeEditTargets() {
    const QSet<qint64> before{20,50};
    assert(!NativeEditMarkerPlacement::createdAt(before,before,112567));
    assert(NativeEditMarkerPlacement::createdAt(before,{20,50,112567},112567));
    assert(!NativeEditMarkerPlacement::createdAt(before,{20,50,112567},50));
    assert(!NativeEditMarkerPlacement::createdAt(before,{20,50,112567,112568},112567));
    assert(!NativeEditMarkerPlacement::createdAt(before,{20,112567},112567));
    QAction paste;
    paste.setObjectName("editPaste");
    QShortcutEvent shortcut(QKeySequence("Ctrl+V"),1);
    QShortcutEvent ambiguous(QKeySequence("Ctrl+V"),1,true);
    assert(NativeEditMenuTrigger::action(&paste,&shortcut)==&paste);
    assert(!NativeEditMenuTrigger::action(&paste,&ambiguous));
    paste.setEnabled(false);
    assert(!NativeEditMenuTrigger::action(&paste,&shortcut));
#if defined(Q_OS_MAC) && QT_VERSION == QT_VERSION_CHECK(5,15,2) && __has_include(<QtCore/private/qobject_p.h>)
    const auto &meta=QPlatformMenuItem::staticMetaObject;
    int signal=0;
    for(int i=0;i<meta.methodCount();++i) {
        const auto method=meta.method(i);
        if(method.methodType()!=QMetaMethod::Signal)continue;
        assert(NativeEditMenuTrigger::activated(meta,signal++)==(method.methodSignature()=="activated()"));
    }
    assert(!NativeEditMenuTrigger::activated(meta,signal));
#endif
    struct Marker : QGraphicsObject {
        bool clicked=false;
        QRectF boundingRect() const override {return {0,0,20,20};}
        void paint(QPainter *,const QStyleOptionGraphicsItem *,QWidget *) override {}
        void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override {
            clicked=event->button()==Qt::LeftButton && event->pos()==boundingRect().center() &&
                    event->scenePos()==mapToScene(event->pos());
            event->accept();
        }
    };
    QGraphicsScene scene,other;
    QGraphicsView view(&scene),foreign(&other);
    Marker item;
    view.setSceneRect(0,0,400,300);
    scene.addItem(&item);
    item.setPos(5000,20);
    assert(!NativeMarkerBoxEdit::request(foreign,&item) && !item.clicked);
    assert(NativeMarkerBoxEdit::request(view,&item) && item.clicked);
}

static void markerFields() {
    QImage glyph(16,16,QImage::Format_ARGB32_Premultiplied);
    glyph.fill(Qt::transparent);
    QPainter paint(&glyph);
    paint.fillRect(1,1,8,12,QColor("#43dc00"));
    paint.fillRect(1,1,1,12,Qt::black);
    paint.end();
    assert(NativeMarkerSwatches::sample(glyph)==QColor("#43dc00"));
    QStandardItemModel index(1,5);
    index.setHorizontalHeaderLabels({"#","Name","Start TC","End TC","Keywords"});
    const QStringList values{"1","Flick on the Light","00:09:06:11","00:12:32:11","Music"};
    for(int i=0;i<values.size();++i)index.setData(index.index(0,i),values[i]);
    const auto row=NativeMarkerBoxes::columns(index.index(0,1));
    MarkerPresentation frame;
    MarkerProjection item{{"timeline",{},13115},{},"Green"};
    item.text.name=values[1];
    item.frameCount=206*24;
    frame.markers.append(item);
    const auto target=NativeMarkerBoxes::resolve(row,frame,"timeline");
    assert(target && target->frame==13115);
    const auto content=NativeMarkerBoxes::fields(item,24,row);
    assert(content.text.time==values[2] && content.columns["End TC"]==values[3] &&
           content.columns["Marker Number"]=="1" && content.columns["Keywords"]=="Music");
    frame.markers.append(item);
    assert(!NativeMarkerBoxes::resolve(row,frame,"timeline"));
    const auto clock=MarkerTimecode::parse("00:09:06:11",24);
    auto timed=item;
    timed.anchor.frame=13115;
    timed.text.time=values[2];
    timed.frameCount=206*24;
    const auto inferred=NativeMarkerBoxes::fields(timed,0);
    assert(inferred.columns["Duration"]=="00:03:26:00" && inferred.columns["End TC"]==values[3]);
    timed.text.time.clear();
    assert(NativeMarkerBoxes::fields(timed,0).text.time.isEmpty());
    assert(clock && clock->end("00:09:06:11",206*24)=="00:12:32:11");
    const auto drop=MarkerTimecode::parse("01:00:59;29",30);
    assert(drop && drop->end("01:00:59;29",2)=="01:01:00;03");
    assert(drop->end("01:09:59;29",2)=="01:10:00;01");
    for(const auto &entry:MarkerColorCommands::stock()) {
        for(const auto &suffix:QStringList{"","L","R","Small","SmallL","SmallR"})
            assert(MacNativeMarkerIdentity::pixmapColor("Marker"+entry.first+suffix)==entry.first);
    }
    assert(MacNativeMarkerIdentity::pixmapColor("MarkerBlueUnknown").isEmpty());
    const QByteArray name="testing 12",notes(296,'X');
    quint64 first[10]{},second[10]{},third[10]{},tag[12]{},payload[28]{};
    const QByteArray duration="231";
    const auto put=[](quint64 *field,const QByteArray &data) {
        field[2]=quintptr(data.constData());
        const quint32 length=data.size();
        std::memcpy(reinterpret_cast<char *>(field)+0x3c,&length,sizeof(length));
    };
    put(first,notes);
    put(second,duration);
    put(third,name);
    first[1]=quintptr(second);
    second[1]=quintptr(third);
    tag[3]=quintptr(payload);
    tag[4]=1;
    const QByteArray color="Green";
    payload[0]=quintptr(color.constData());
    const quint32 colorLength=color.size();
    std::memcpy(reinterpret_cast<char *>(payload)+0x2c,&colorLength,sizeof(colorLength));
    payload[11]=quintptr(first);
    payload[12]=3;
    const auto marker=NativeEditMarkerText::fields(quintptr(tag));
    assert(marker.color=="Green");
    assert(marker.duration==231 && marker.text.combined()=="testing 12 / "+QString(296,'X'));
    const MacNativeMarkerIdentity::Range range{0,50,250,1};
    const auto durationMarker=NativeFairlightMarkerProjection::project(marker,"timeline",range,{0,40,800,400},12);
    assert(durationMarker.head.isEmpty() && durationMarker.duration.left()==-200);
    assert(durationMarker.visibleDuration==QRectF(0,28,720,12));
    assert(durationMarker.span().tintBounds({0,40,800,400})==QRectF(0,40,720,400));
    const QByteArray copied="different native payload";
    payload[19]=quintptr(copied.constData());
    const quint32 copiedLength=copied.size();
    std::memcpy(reinterpret_cast<char *>(payload)+0x98+0x2c,&copiedLength,sizeof(copiedLength));
    const auto identity=NativeEditMarkerText::identity(quintptr(tag),marker,true);
    assert(identity.token==quintptr(payload) && !identity.payloadKey.isEmpty());
    assert(NativeEditMarkerText::identity(quintptr(tag),marker,false).payloadKey.isEmpty());
    payload[12]=1000;
    assert(NativeEditMarkerText::fields(quintptr(tag)).text==MarkerText{});
    assert(NativeEditMarkerText::fields(quintptr(tag)).color=="Green");
    for(const qreal scale:{.7,1.,2.,3.}) {
        const QRectF full(100*scale,5*scale,220*scale,16*scale);
        const QRect visible=full.toAlignedRect();
        auto rangeMarker=MarkerProjection::fromBounds({"timeline",{},42},"Green",full,visible,scale);
        NativeEditMarkerProjection::alignDuration(rangeMarker,full,visible);
        assert(qAbs(rangeMarker.duration.left()-108*scale)<.001);
        assert(qAbs(rangeMarker.duration.right()-312*scale)<.001);
        assert(rangeMarker.head.center().x()==rangeMarker.duration.left());
        NativeEditMarkerProjection::alignDuration(rangeMarker,full,full.adjusted(60*scale,0,0,0));
        assert(rangeMarker.visibleDuration.left()==160*scale && rangeMarker.duration.left()<rangeMarker.visibleDuration.left());
    }
}

static void mixedDragPaint(MarkerPaintStore &store) {
    QGraphicsScene scene;
    scene.setSceneRect(0,0,500,180);
    auto *native=new QGraphicsWidget;
    native->setGeometry(30,0,100,16);
    native->setAutoFillBackground(true);
    QPalette green;
    green.setColor(QPalette::Window,Qt::green);
    native->setPalette(green);
    native->setOpacity(.8);
    scene.addItem(native);
    QWidget surface;
    surface.resize(500,180);
    MarkerPaintLayer layer(&surface,store);
    MarkerPresentation original;
    original.tracks={0,16,500,164};
    const MarkerAnchor owner{"mixed",{},100};
    auto marker=MarkerProjection::fromBounds(owner,"Green",{30,0,100,16},{30,0,100,16},1);
    marker.selected=true;
    original.markers.append(marker);
    original.markers.append({{"mixed",{},400},{410,0,12,16},"Blue"});
    auto custom=MarkerColorCommands::stockPreset("Custom",Qt::red);
    assert(store.assign(owner,&custom,"Green"));
    MarkerLineOverrides line;
    line.tint=true;
    assert(store.overrideLine(owner,line));
    NativeRulerDragPaint paint;
    const auto draw=[&](MarkerPresentation frame){
        QImage image(surface.size(),QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        QPainter painter(&image);
        scene.render(&painter);
        layer.present(std::move(frame));
        layer.render(&painter,layer.mask().boundingRect().topLeft(),layer.mask(),QWidget::DrawChildren);
        painter.end();
        return image;
    };
    assert(draw(original).pixelColor(75,8).green()>0);
    paint.hide(native);
    assert(native->isVisible() && scene.items().contains(native));
    auto moving=original;
    MarkerFrameAxis axis;
    axis.observe(100,30,101,100);
    assert(NativeRulerDragPaint::pixelOffset(axis,180)==180);
    assert(NativeRulerDragPaint::pixelOffset(axis,-12)==-12);
    NativeRulerDragPaint::project(moving,{100},NativeRulerDragPaint::pixelOffset(axis,180),false);
    axis.observe(100,30,101,50);
    assert(NativeRulerDragPaint::pixelOffset(axis,180)==90);
    assert(NativeRulerDragPaint::pixelOffset({},180)==0);
    assert(moving.markers.size()==2 && moving.markers.last()==original.markers.last());
    const auto moved=draw(moving);
    assert(moved.pixelColor(75,8)==Qt::black && moved.pixelColor(75,90)==Qt::black);
    assert(moved.pixelColor(255,8).red()>0 && moved.pixelColor(255,90).red()>0);
    assert(store.find(owner)->paint==custom);
    paint.restore();
    assert(native->opacity()==.8);
    auto copy=original;
    NativeRulerDragPaint::project(copy,{100},180,true);
    const auto duplicate=draw(copy);
    assert(duplicate.pixelColor(75,8).green()>0 && duplicate.pixelColor(255,8).red()>0);
    paint.hide(native);
    delete native;
    paint.restore();
}

static void mixedDragInput() {
    QWidget surface,native;
    surface.resize(600,300);
    native.resize(300,150);
    TimelineInputRouter router(&surface,&native,[](QPointF pos){return pos/2;},[]{return 2.;});
    for(const bool fromMarker:{false,true})for(const bool move:{false,true}) {
        RulerDragInput input;
        QVector<QEvent::Type> events;
        QVector<QPointF> positions;
        router.beforePointer=[&](const QMouseEvent &event,QPointF pos){
            if(event.type()!=QEvent::MouseMove)assert(input.forwarding());
            if(event.type()==QEvent::MouseButtonPress) {
                QMouseEvent nested(QEvent::MouseButtonPress,QPointF(5,5),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
                QApplication::sendEvent(&native,&nested);
                assert(input.forwarding() && input.owns(&surface));
            }
            events.append(event.type());
            positions.append(pos);
        };
        const QPoint origin=fromMarker?QPoint(30,12):QPoint(100,80);
        const auto global=surface.mapToGlobal(origin);
        QMouseEvent press(QEvent::MouseButtonPress,origin,global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        input.begin(&surface,press,fromMarker?std::optional<QPoint>(surface.mapToGlobal({100,80})):std::nullopt);
        assert(input.owns(&surface) && !input.forwarding());
        if(move) {
            const QPoint delta(42,0);
            QMouseEvent motion(QEvent::MouseMove,origin+delta,global+delta,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
            if(!input.motion(&surface,motion))QApplication::sendEvent(&surface,&motion);
            assert(input.preview()==42);
        }
        const auto end=origin+QPoint(move?42:0,0);
        QMouseEvent release(QEvent::MouseButtonRelease,end,surface.mapToGlobal(end),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        assert(input.moved(release)==move);
        input.release(release);
        assert(!input.owns(&surface));
        if(!move && fromMarker){assert(events.isEmpty());continue;}
        assert(events.size()==(move?3:2));
        assert(events.first()==QEvent::MouseButtonPress && events.last()==QEvent::MouseButtonRelease);
        assert(positions.first()==QPointF(50,40) && positions.last()==QPointF(move?71:50,40));
    }
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir temp;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temp.path().toUtf8());
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",temp.filePath("display.json").toUtf8());
    qputenv("OPENGATE_MARKER_DIALOG_FILE",temp.filePath("dialog.json").toUtf8());
    nativeEditTargets();
    markerFields();
    mixedDragInput();
    MarkerPaintStore store(temp.path());
    mixedDragPaint(store);
    {
        QGraphicsScene scene;
        QGraphicsView view(&scene);
        view.setAttribute(Qt::WA_DontShowOnScreen);
        view.resize(800,420);
        view.setSceneRect(0,0,800,420);
        view.show();
        auto *cursor=new UiTiNeedleItem;
        scene.addItem(cursor);
        cursor->setX(102);
        auto *fullGuide=scene.addRect(188,0,4,400,Qt::NoPen,Qt::gray);
        fullGuide->setZValue(30);
        auto *guide=scene.addRect(80,64,4,340,Qt::NoPen,Qt::gray);
        guide->setZValue(20);
        NativeEditMarkerProjection projection(&view);
        MarkerPaintLayer layer(view.viewport(),store);
        auto initial=projection.collect("timeline");
        assert(!initial.playhead.isEmpty());
        assert(initial.playhead.rectCount()==1);
        assert(initial.playhead.contains(view.mapFromScene(101,150)));
        assert(!initial.playhead.contains(view.mapFromScene(81,150)));
        assert(!initial.playhead.contains(view.mapFromScene(190,150)));
        assert(!NativeEditTiming::playhead(&view));
        layer.present(initial);
        const auto mapping=projection.mapping();
        cursor->moveBy(30,0);
        const auto next=projection.playhead(scene.items());
        assert(!projection.updatePlayhead(layer,view.viewport()->rect(),mapping));
        assert(projection.updatePlayhead(layer,initial.playhead+next,mapping));
        assert(layer.current().playhead==next);
        // A narrow repaint can arrive before the rest of a pan. The cursor
        // strips alone cannot establish that the timeline is stationary.
        view.setSceneRect(0,0,1600,420);
        view.horizontalScrollBar()->setValue(40);
        const auto panned=projection.playhead(scene.items());
        assert(!panned.isEmpty() && panned!=next);
        assert(!projection.updatePlayhead(layer,next+panned,mapping));
        assert(layer.current().playhead==next);
        layer.present(projection.collect("timeline"));
        assert(layer.current().playhead==panned);
        cursor->hide();
        assert(projection.playhead(scene.items()).isEmpty());
        assert(projection.updatePlayhead(layer,panned,projection.mapping()));
        assert(layer.current().playhead.isEmpty());
        scene.removeItem(cursor);
        delete cursor;
        assert(projection.collect("timeline").playhead.isEmpty());
        // A native item without a QObject still has scene identity. Its
        // guide must stay excluded as the needle goes out of view and back.
        auto *plain=scene.addRect(200,0,8,400,Qt::NoPen,Qt::red);
        const auto address=quintptr(static_cast<QGraphicsItem *>(plain));
        assert(TimelinePlayhead::needle(scene.items(),address)==plain);
        assert(TimelinePlayhead::visible(view,*plain));
        plain->setX(1200);
        assert(!TimelinePlayhead::visible(view,*plain));
        assert(TimelinePlayhead::visible(view,*fullGuide));
        plain->setX(0);
        assert(TimelinePlayhead::visible(view,*plain));
        scene.removeItem(plain);
        assert(!TimelinePlayhead::needle(scene.items(),address));
        delete plain;
    }
    const MarkerAnchor anchor{"timeline",{},922};
    ColorPreset gradient;
    gradient.name="Funhouse";
    gradient.category="custom";
    gradient.id="funhouse";
    gradient.stops={{"a",QColor("#ffa200"),0,1},{"b",QColor("#83a4ff"),.5,1},{"c",QColor("#ff00c8"),1,1}};
    gradient.angle=90;
    assert(store.recolor(anchor,gradient,{},"Pink"));
    MarkerPaintStore reopened(temp.path());
    assert(reopened.find(anchor,"Purple")->paint==gradient);
    assert(store.assign(anchor,&gradient,"Purple"));
    assert(!store.find(anchor,"Blue"));
    MarkerPresentation frame;
    frame.tracks=QRect(80,30,720,370);
    frame.markers={MarkerProjection::fromBounds(anchor,"Purple",{110,4,160,16},{110,4,160,16},1.)};
    MarkerMove move(store);
    move.begin(frame,frame.markers.first(),269);
    move.pointer(320);
    auto preview=frame;
    move.project(preview);
    assert(preview.markers.first().duration.right()==321);
    assert(preview.markers.first().span().tintBounds(frame.tracks).right()==321);
    move.release();
    preview=frame;
    move.project(preview);
    assert(preview.markers==frame.markers);
    move.begin(frame,frame.markers.first(),110);
    move.pointer(130);
    move.project(preview);
    assert(preview.markers.first().duration.left()==130 && preview.markers.first().duration.right()==270);
    QWidget surface;
    surface.setAttribute(Qt::WA_DontShowOnScreen);
    surface.setMouseTracking(true);
    surface.resize(800,420);
    surface.show();
    MarkerPaintLayer layer(&surface,store);
    MarkerBoxSession session(temp.filePath("fields.json"));
    MarkerHover hover(layer,session);
    layer.present(frame);
    QMouseEvent mouse(QEvent::MouseMove,{155,10},Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(&surface,&mouse);
    QToolTip::showText(surface.mapToGlobal({155,10}),"00:00:38:10\ntesting 12\n"+QString(296,'X'));
    QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
    app.processEvents();
    auto *box=surface.findChild<MarkerBox *>("openGateMarkerBox");
    assert(box && box->findChild<QLineEdit *>("openGateMarkerTime")->text()=="00:00:38:10");
    assert(box->findChild<QTextEdit *>("openGateMarkerNotes")->toPlainText()==QString(296,'X'));
    assert(box->width()==320 && box->height()>box->fontMetrics().height()*4);
    assert(!QToolTip::isVisible() && !layer.current().markers.first().labelBounds().isEmpty());
    QDialog dialog;
    NativeMarkerBoxEdit::conceal(dialog);
    assert(dialog.testAttribute(Qt::WA_DontShowOnScreen));
    NativeMarkerBoxEdit::release(dialog);
    assert(!dialog.testAttribute(Qt::WA_DontShowOnScreen));
    dialog.setObjectName("UiTagNote");
    QLineEdit name(&dialog);
    name.setObjectName("m_MarkerNameValueEdit");
    QPushButton blue(&dialog),cyan(&dialog);
    blue.setObjectName("btnBlue");
    cyan.setObjectName("btnCyan");
    blue.setGeometry(142,40,16,16);
    cyan.setGeometry(160,40,16,16);
    QWidget footer(&dialog);
    footer.setObjectName("framePopupBtns");
    footer.setGeometry(0,70,400,40);
    QPushButton remove(&footer),done(&footer);
    remove.setObjectName("m_DeleteButton");
    remove.setGeometry(20,10,140,24);
    done.setObjectName("btnDone");
    done.setGeometry(240,10,140,24);
    dialog.setFixedSize(400,120);
    dialog.show();
    ColorPalette palette(temp.filePath("colors.json"));
    assert(palette.replace({{{"custom","Custom"}},{gradient}}).isEmpty());
    QString previewId,committed;
    NativeMarkerDialog::attach(dialog,palette,"funhouse",[&](const ColorPreset &p){committed=p.id;},
                               [&](const ColorPreset &p){previewId=p.id;});
    auto *swatch=dialog.findChild<QToolButton *>("openGateMarkerSwatch_funhouse");
    assert(swatch && swatch->isChecked() && swatch->width()==18);
    assert(swatch->mapTo(&dialog,swatch->rect().center()).x()==blue.mapTo(&dialog,blue.rect().center()).x());
    blue.click();
    assert(!swatch->isChecked() && previewId=="resolve-marker-blue" && committed.isEmpty());
    swatch->click();
    assert(previewId=="funhouse" && committed.isEmpty());
    done.click();
    assert(committed=="funhouse");
    QLineEdit start(&dialog),duration(&dialog);
    start.setText("00:13:06:22");
    duration.setText("00:04:01:00");
    assert(NativeMarkerBoxEdit::timing(dialog)==QStringList({"00:13:06:22","00:04:01:00"}));
    QTextEdit notes(&dialog);
    notes.setObjectName("m_MarkerNotesValueEdit");
    QTextEdit other(&dialog);
    other.setReadOnly(true);
    name.setText("Song 5");
    notes.setPlainText("Original");
    const MarkerText before{"00:13:06:22","Song 5","Original"};
    const MarkerText next{before.time,"New name","New notes"};
    int accepts=0;
    QObject::connect(&done,&QPushButton::clicked,[&]{++accepts;});
    NativeMarkerBoxEdit::mirror(dialog,*box);
    assert(NativeMarkerBoxEdit::synchronize(dialog,before,next));
    assert(box->findChild<QLineEdit *>("openGateMarkerName")->text()==next.name);
    assert(box->findChild<QTextEdit *>("openGateMarkerNotes")->toPlainText()==next.notes);
    NativeMarkerBoxEdit::disconnectMirror(dialog);
    assert(accepts==0 && name.text()==next.name && notes.toPlainText()==next.notes);
    name.setText(before.name);
    notes.setPlainText(before.notes);
    done.move(15,10);
    assert(NativeMarkerBoxEdit::apply(dialog,before,next));
    assert(accepts==1);
    assert(name.text()==next.name && notes.toPlainText()==next.notes);
    assert(!NativeMarkerBoxEdit::apply(dialog,before,next));
    auto *inlineBox=session.createBox(&surface);
    inlineBox->showContent({before,{}},Qt::blue);
    inlineBox->show();
    inlineBox->place=[](MarkerBox::Placement){};
    inlineBox->commit=[](const MarkerText &,const MarkerText &){};
    auto *boxName=inlineBox->findChild<QLineEdit *>("openGateMarkerName");
    auto *boxNotes=inlineBox->findChild<QTextEdit *>("openGateMarkerNotes");
    QMouseEvent startEdit(QEvent::MouseButtonDblClick,{5,5},Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    name.setText(before.name);
    notes.setPlainText(before.notes);
    QApplication::sendEvent(boxName,&startEdit);
    assert(inlineBox->draft() && NativeMarkerBoxEdit::mirror(dialog,*inlineBox));
    boxName->setText("During typing");
    boxNotes->setPlainText("Line one\nLine two");
    assert(name.text()=="During typing" && notes.toPlainText()=="Line one\nLine two" && accepts==1);
    notes.setPlainText("Edited in Resolve");
    assert(boxNotes->toPlainText()=="Edited in Resolve");
    boxNotes->setPlainText("And back");
    assert(notes.toPlainText()=="And back" && accepts==1);
    inlineBox->finishEdit(true);
    assert(accepts==2 && !inlineBox->draft());
    NativeMarkerBoxEdit::disconnectMirror(dialog);
    inlineBox->showContent({before,{}},Qt::blue);
    name.setText(before.name);
    notes.setPlainText(before.notes);
    QApplication::sendEvent(boxName,&startEdit);
    assert(NativeMarkerBoxEdit::mirror(dialog,*inlineBox));
    boxName->setText("Cancel");
    inlineBox->finishEdit(false);
    assert(accepts==2 && boxName->text()==before.name);
    NativeMarkerBoxEdit::disconnectMirror(dialog);
    delete inlineBox;
    {
        using Selection=RulerMarkerSelection;
        const auto forward=Selection::direction("native-shortcut:Z | timelineSelectClipsForwardSelectAllAfter");
        const auto backward=Selection::direction("editSelectClipsSelectAllBefore");
        assert(forward==Selection::Direction::Forward && backward==Selection::Direction::Backward);
        assert(Selection::direction("editSelectClipsSelectAllAfter | editSelectClipsSelectAllBefore")==backward);
        assert(!Selection::direction("timelineVideoOptionsRippleTimelineMarkers"));
        assert(!Selection::direction("native-shortcut:Z"));
        Selection selection;
        const MarkerAnchor cut{"sequence",{},100};
        const MarkerAnchor clip{"sequence","clip",100};
        const QSet<qint64> ruler{50,100,160,8000};
        selection.select(cut.timeline,*forward,100,ruler);
        assert((selection.selected()==QSet<qint64>{100,160,8000}));
        assert(selection.contains(cut) && !selection.contains(clip) && !selection.toggle(clip));
        assert(selection.toggle(cut) && !selection.contains(cut));
        assert(selection.toggle({"sequence",{},50}) && selection.contains({"sequence",{},50}));
        assert(!selection.toggle({"other",{},100}));
        selection.select(cut.timeline,*backward,100,ruler);
        assert((selection.selected()==QSet<qint64>{50}));
        selection.select(cut.timeline,*backward,101,ruler);
        assert((selection.selected()==QSet<qint64>{50,100}));
        selection.clear();
        assert(!selection.contains(cut) && selection.toggle(cut));
        assert(selection.contains(cut) && selection.toggle({"sequence",{},50}));
        assert(Selection::canMove(ruler,selection.selected(),50));
        assert(!Selection::canMove(ruler,selection.selected(),60));
        assert(!Selection::canMove(ruler,selection.selected(),-51));
        selection.relocate(cut.timeline,{50,100},50);
        assert((selection.selected()==QSet<qint64>{100,150}));
        using Click=Selection::Click;
        assert(selection.press(&cut,Qt::ShiftModifier,false,false)==Click::Consumed);
        assert(!selection.contains(cut));
        assert(selection.press(&cut,Qt::ShiftModifier,false,false)==Click::Consumed);
        assert(selection.press(&clip,Qt::ShiftModifier,true,false)==Click::Unchanged);
        assert(selection.press(nullptr,Qt::NoModifier,true,true)==Click::Unchanged);
        assert(selection.press(nullptr,Qt::NoModifier,false,false)==Click::Unchanged);
        assert(selection.press(nullptr,Qt::NoModifier,true,false)==Click::Changed);
        assert(selection.selected().isEmpty());
        MarkerPresentation mixed;
        mixed.markers={MarkerProjection{cut,{110,10,12,16},"Red"},
                       MarkerProjection{clip,{120,80,12,16},"Blue"},
                       MarkerProjection::fromBounds({cut.timeline,{},160},"Green",{190,10,100,16},{190,10,100,16},1.)};
        assert(selection.preview(cut.timeline,mixed,{100,0,150,110},{}));
        assert((selection.selected()==QSet<qint64>{100,160}));
        assert(selection.preview(cut.timeline,mixed,{100,0,45,110},{}));
        assert(selection.selected()==QSet<qint64>{100});
        assert(!selection.preview(cut.timeline,mixed,{100,0,50,110},{}));
        assert(selection.preview(cut.timeline,mixed,{100,50,150,80},{160}));
        assert(selection.selected()==QSet<qint64>{160});
        selection.marquee(cut.timeline,mixed,{100,0,150,110},false);
        assert((selection.selected()==QSet<qint64>{100,160}));
        selection.marquee(cut.timeline,mixed,{100,50,150,80},true);
        assert((selection.selected()==QSet<qint64>{100,160}));
        selection.marquee(cut.timeline,mixed,{100,50,150,80},false);
        assert(selection.selected().isEmpty());
    }
    {
        // The native ruler stores a frame and a fractional offset in each
        // tree node. A marker outside the viewport still belongs to Z or X.
        using Reader=NativeEditMarkerText;
        struct Node {
            quintptr parent=0,left=0,right=0;
            Reader::Position key;
            quintptr marker=0;
        };
        static_assert(offsetof(Node,key)==0x18 && offsetof(Node,marker)==0x28);
        Node earlier{0,0,0,{80,0.25}};
        Node later{0,0,0,{8000,0.75}};
        Node middle{0,quintptr(&earlier),quintptr(&later),{100,0}};
        Reader source{quintptr(&middle)};
        const auto positions=source.positions();
        assert(positions && positions->size()==3 && positions->value(8000)==0.75);
        assert(source.atFrame(80) && source.atFrame(8000) && !source.atFrame(81));
        RulerMarkerSelection selection;
        using Direction=RulerMarkerSelection::Direction;
        selection.select("one",Direction::Forward,100,*source.rulerFrames());
        assert((selection.selected()==QSet<qint64>{100,8000}));
        const auto forward=NativeRulerMarkerMove::plan(*positions,selection.selected(),20);
        assert(forward && forward->sources.rbegin()->fraction==0.75);
        assert(forward->expected.value(8020)==0.75 && forward->expected.value(80)==0.25);
        selection.select("one",Direction::Backward,100,*source.rulerFrames());
        assert((selection.selected()==QSet<qint64>{80}));
        const auto backward=NativeRulerMarkerMove::plan(*positions,selection.selected(),-10);
        assert(backward && backward->expected.value(70)==0.25);
        assert(!NativeRulerMarkerMove::plan(*positions,selection.selected(),20));
        const char *reason=nullptr;
        later.key={100,0.75};
        assert(!source.rulerFrames(&reason) && QString::fromLatin1(reason)=="shared-frame");
        assert(!source.atFrame(100));
        later.key={8000,1.5};
        assert(!source.rulerFrames(&reason) && QString::fromLatin1(reason)=="invalid-position");
    }
    {
        const NativeEditTiming::Position playhead{4018,0};
        assert(playhead.whole()==4018);
        assert((!NativeEditTiming::Position{-1,0}.whole()));
        assert((!NativeEditTiming::Position{4018,2}.whole()));
        RulerMarkerSelection selection;
        const QSet<qint64> ruler{200,1700,4017,4018,4020,8000};
        for(double zoom:{.125,1.,8.}) {
            MarkerFrameAxis axis;
            axis.observe(1700,zoom*50,20,zoom*19);
            selection.select("timeline",RulerMarkerSelection::Direction::Backward,*playhead.whole(),ruler);
            assert((selection.selected()==QSet<qint64>{200,1700,4017}));
            selection.select("timeline",RulerMarkerSelection::Direction::Forward,*playhead.whole(),ruler);
            assert((selection.selected()==QSet<qint64>{4018,4020,8000}));
        }
        TimelineClipDisplacement motion({{"first",{100,75,0,0}},{"second",{250,60,.25,.5}}});
        TimelineClipDisplacement::Positions moved{{"second",{260,60,.25,.5}},{"first",{110,75,0,0}}};
        assert(motion.measure(moved)==10);
        moved["first"].start-=20;
        assert(!motion.measure(moved));
        moved["second"].start-=20;
        assert(motion.measure(moved)==-10);
        moved["first"].duration=85;
        assert(!motion.measure(moved));
        moved["first"].duration=75;
        moved["second"].startFraction=.5;
        assert(!motion.measure(moved));
        moved.remove("second");
        assert(!motion.measure(moved));
    }
    {
        auto range=MarkerProjection::fromBounds({"timeline",{},100},"Green",
            QRectF(30,10,160,16),QRect(30,10,160,16),1);
        const auto head=range.head;
        range.translatePreview(40,QRect(20,0,200,300));
        assert(range.head==head.translated(40,0));
        assert(range.duration==QRectF(70,10,160,16));
        assert(range.visibleDuration==QRectF(70,10,150,16));
        assert(range.anchor.frame==100);
    }
    std::puts("PASS: marker tags, native fields, fallback paint, range handles, direct hover, native swatch spacing and ruler selection.");
}
