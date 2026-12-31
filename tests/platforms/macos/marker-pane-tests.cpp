// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/nativemarkerpaint.h"
#include "timelineplayheadfixture.h"
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;
static void checkPanLog(const QString &path) {
    QEventLoop settle;
    QTimer::singleShot(280,&settle,&QEventLoop::quit);
    settle.exec();
    flushDiagnostics();
    QFile log(path);
    assert(log.open(QIODevice::ReadOnly));
    while(!log.atEnd()) {
        const auto record=QJsonDocument::fromJson(log.readLine()).object();
        if(record["event"]!="marker.paint.pan" || !record["pan_count"].toInt() ||
           !record["box_moves"].toInt())continue;
        assert(record["start_offset"]!=record["end_offset"]);
        assert(record["full"].toInt()>0 && record["cursor_only"].toInt()==0);
        assert(record["boxes"].toArray().size()==1);
        const auto box=record["boxes"].toArray().first().toObject();
        assert(box["marker_frame"].toInt()==100 && box["pin_frame"].toInt()==100);
        assert(record["cursor_source"]=="needle" && record["ruler"].isObject());
        assert(box["holes"].toObject()["count"].toInt()==1);
        assert(record["projected_cursor"].toObject()["count"].toInt()==1);
        assert(record["box_paint"].toObject()["count"].toInt()>0);
        assert(record["projected_cursor"]==record["live_cursor"]);
        return;
    }
    assert(false && "Missing marker pan trace");
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir directory;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",directory.path().toUtf8());
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",directory.filePath("display.json").toUtf8());
    MarkerPaintStore records(directory.path());
    MarkerPaintAudit audit(&app);
    NativeMarkerPanes panes(records,audit,directory.filePath("fields.json"));
    QWidget window;
    window.setAttribute(Qt::WA_DontShowOnScreen);
    window.resize(1600,480);
    QGraphicsScene scene1,scene2;
    QGraphicsView first(&scene1,&window),second(&scene2,&window);
    first.setGeometry(0,0,800,480);
    second.setGeometry(800,0,800,480);
    window.show();
    app.processEvents();
    auto *a=panes.activate(&first,"one",false);
    auto *b=panes.activate(&second,"two",false);
    assert(a && b && a!=b && a->layer!=b->layer);
    {
        auto *display=ColorDisplaySettings::shared();
        assert(display && display->setRulerMarkersInAllTracks(true).isEmpty());
        auto *active=a;
        NativeRulerMarkerSelection commands(panes,[]{},[&]{return active;},
            [&](const NativeMarkerPanes::Pane &owner)->std::optional<NativeRulerMarkerSelection::Cursor>{
                return NativeRulerMarkerSelection::Cursor{&owner==a?100:150,{50,100,150}};
            });
        auto *activity=NativeCommandActivity::shared();
        const auto run=[&](const QString &id) {
            activity->completed(id);
            app.processEvents();
        };
        run("timelineSelectClipsForwardSelectAllAfter");
        assert((a->selection.selected()==QSet<qint64>{100,150}) && b->selection.selected().isEmpty());
        active=b;
        run("timelineSelectClipsBackwardSelectAllBefore");
        assert((a->selection.selected()==QSet<qint64>{100,150}));
        assert((b->selection.selected()==QSet<qint64>{50,100}));
        active=nullptr;
        run("editDeselectAll");
        assert(!a->selection.selected().isEmpty() && !b->selection.selected().isEmpty());
        active=b;
        run("editDeselectAll");
        assert(b->selection.selected().isEmpty() && a->selection.contains({"one",{},100}));
        commands.clear();
    }
    const auto show=[](NativeMarkerPanes::Pane &pane,int x) {
        MarkerPresentation projection;
        projection.tracks={40,32,740,420};
        projection.playhead=NativeEditMarkerProjection(pane.view).playhead(pane.scene->items());
        const MarkerAnchor anchor{pane.timeline,{},100};
        MarkerProjection point{anchor,QRectF(x-6,8,12,15),"Blue"};
        point.text={"00:00:04:04",pane.timeline,{}};
        projection.markers.append(point);
        MarkerFrameAxis axis;
        axis.observe(100,x);
        pane.present(projection,axis,false);
        return pane.boxes.placement().open(anchor,{point.text,{}},Qt::blue);
    };
    auto *box1=show(*a,160);
    auto *box2=show(*b,400);
    assert(box1 && box2 && box1->isVisible() && box2->isVisible());
    auto *button=box1->findChild<QToolButton *>("openGateMarkerBoxFieldButton");
    auto *menu=box1->findChild<QMenu *>("openGateMarkerBoxFields");
    assert(button && button->isVisible() && menu);
    button->click();
    app.processEvents();
    assert(menu->isVisible());
    for(auto *choice:menu->actions()) {
        if(choice->data()!="Start TC" && choice->data()!="Notes")continue;
        assert(choice->isChecked());
        const auto point=menu->actionGeometry(choice).center();
        QMouseEvent release(QEvent::MouseButtonRelease,point,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        app.sendEvent(menu,&release);
        assert(menu->isVisible() && !choice->isChecked());
    }
    menu->hide();
    for(auto *box:{box1,box2}) {
        assert(box->findChild<QLineEdit *>("openGateMarkerTime")->isHidden());
        assert(box->findChild<QTextEdit *>("openGateMarkerNotes")->isHidden());
    }
    box2->selectField("Start TC",true);
    box2->selectField("Notes",true);
    assert(box1->findChild<QLineEdit *>("openGateMarkerTime")->isVisible());
    assert(box1->findChild<QTextEdit *>("openGateMarkerNotes")->isVisible());
    assert(box1->parentWidget()==first.viewport() && box2->parentWidget()==second.viewport());
    assert(box1->x()==160 && box2->x()==400);
    assert(!a->boxes.contains({"two",{},100}) && !b->boxes.contains({"one",{},100}));
    box1->commit=[](const MarkerText &,const MarkerText &){};
    auto *name=box1->findChild<QLineEdit *>("openGateMarkerName");
    const QPoint at(6,6);
    QMouseEvent press(QEvent::MouseButtonPress,at,name->mapToGlobal(at),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,at,name->mapToGlobal(at),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(name,&press);
    app.sendEvent(name,&release);
    assert(box1->draft());
    name->setText("Draft");
    show(*a,160);
    assert(a->layer->current().markers.first().text.name=="Draft");
    assert(b->layer->current().markers.first().text.name=="two");
    box1->finishEdit(false);
    show(*a,160);
    assert(a->layer->current().markers.first().text.name=="one");
    assert(panes.activate(&first,"one",false)==a);
    first.setSceneRect(0,0,1600,480);
    auto *needle=new UiTiNeedleItem;
    scene1.addItem(needle);
    needle->setX(372);
    first.horizontalScrollBar()->setValue(40);
    assert(show(*a,240)==box1 && box1->x()==240 && box2->x()==400);
    checkPanLog(directory.filePath("events.jsonl"));
    assert(show(*b,-800)==box2 && box2->isHidden() && box1->isVisible());
    assert(show(*b,390)==box2 && box2->isVisible() && box1->x()==240);
    panes.suspend();
    assert(box1->isHidden() && box2->isHidden());
    assert(panes.activate(&first,"one",false)==a);
    assert(show(*a,170)==box1 && box1->isVisible() && box2->isHidden());
    assert(panes.activate(&second,"two",false)==b);
    assert(show(*b,420)==box2 && box2->isVisible() && box1->isVisible());
    a->boxes.placement().remove(100);
    assert(!a->boxes.contains({"one",{},100}) && b->boxes.contains({"two",{},100}));
    assert(box2->isVisible() && box2->parentWidget()==second.viewport());
    b->boxes.placement().remove(100);
    // The lower pane switches to Select Timeline. The upper scene is
    // still visible, with its own saved paint and no active command target.
    first.setObjectName("m_TiTimelineView");
    second.setObjectName("m_TiTimelineView");
    const auto id=QUuid::createUuid();
    const auto timeline=id.toString(QUuid::WithoutBraces);
    first.setProperty("sequenceId",id);
    const auto identify=[](QGraphicsView *view){return view->property("sequenceId").toUuid();};
    auto *upper=panes.synchronize("edit",timeline,false,identify);
    assert(upper && upper->view==&first);
    const MarkerAnchor anchor{timeline,{},100};
    ColorPreset gradient;
    gradient.id="sunset";
    gradient.name="Sunset";
    gradient.category="custom";
    gradient.stops={{"start",Qt::red,0,1},{"end",Qt::blue,1,1}};
    assert(records.assign(anchor,&gradient,"Blue"));
    QPointer<MarkerPaintLayer> retained=upper->layer;
    assert(!panes.synchronize("edit",{},false,identify));
    assert(retained && retained->parentWidget()==first.viewport());
    assert(records.find(anchor,"Blue")->paint==gradient);
    assert(panes.synchronize("edit",timeline,false,identify)==upper);
    assert(upper->layer==retained);
    assert(!panes.synchronize("cut",{},false,identify) && !retained);
    std::puts("PASS: same-frame pins, separate owners, focus changes, independent pan and close");
}
