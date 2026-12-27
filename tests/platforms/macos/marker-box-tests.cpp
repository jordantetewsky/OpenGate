// SPDX-License-Identifier: MIT
#include "../../../src/core/markerboxsession.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir directory;
    const auto path=directory.filePath("fields.json");
    QWidget surface;
    surface.resize(1050,650);
    surface.show();
    MarkerBoxSession session(path);
    const QRect tracks(100,42,900,580);
    MarkerFrameAxis axis;
    axis.observe(100,240,101,200);
    session.present(&surface,"A",tracks,axis);
    const MarkerAnchor anchor{"A",{},100};
    const MarkerBoxContent content{{"00:09:06:11","Flick on the Light",QString(480,'W')},
                                   {{"End TC","00:12:32:11"},{"Marker Number","1"}}};
    auto *box=session.open(anchor,content,Qt::green);
    assert(box && box->isVisible() && box->x()==240);
    assert(session.open(anchor,content,Qt::green)==box && session.count()==1);
    auto *text=box->findChild<QTextEdit *>("openGateMarkerBoxText");
    auto *handle=box->findChild<QLabel *>("openGateMarkerBoxHandle");
    assert(text && handle->text().contains("00:12:32:11"));
    box->resize(196,270);
    app.processEvents();
    const auto narrow=text->document()->size().height();
    box->resize(530,115);
    app.processEvents();
    assert(text->document()->size().height()<narrow && text->verticalScrollBarPolicy()==Qt::ScrollBarAsNeeded);
    const auto start=handle->mapToGlobal({5,5});
    const QPoint delta(84,80);
    QMouseEvent press(QEvent::MouseButtonPress,{5,5},start,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent drag(QEvent::MouseMove,{5,5},start+delta,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,{5,5},start+delta,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    app.sendEvent(handle,&press);
    app.sendEvent(handle,&drag);
    app.sendEvent(handle,&release);
    assert(box->pos()==QPoint(324,130));
    MarkerAnchor edited;
    session.edit=[&](MarkerAnchor owner){edited=owner;};
    QMouseEvent doubleClick(QEvent::MouseButtonDblClick,{5,5},start+delta,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    app.sendEvent(text->viewport(),&doubleClick);
    assert(edited.key()==anchor.key());
    MarkerText saved;
    box->commit=[&](const MarkerText &before,const MarkerText &next){
        assert(before==content.text);
        saved=next;
    };
    app.sendEvent(text->viewport(),&doubleClick);
    auto *name=box->findChild<QLineEdit *>("openGateMarkerName");
    assert(name && name->isVisible());
    name->setText("Inline");
    QKeyEvent accept(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
    app.sendEvent(name,&accept);
    assert(saved.name=="Inline" && text->isVisible());
    auto changed=content;
    changed.text.name="Renamed";
    session.update(100,changed,Qt::red);
    assert(text->toPlainText().startsWith("Renamed"));
    session.occlusion(QRect(400,42,4,580),QRect(500,130,80,100));
    assert(!box->mask().contains({77,10}) && box->mask().contains({200,10}));
    box->behindClips=true;
    box->resized();
    assert(!box->mask().contains({200,10}));
    session.occlusion({},{});
    box->behindClips=false;
    axis.x=-1200;
    session.present(&surface,"A",tracks,axis);
    assert(box->isHidden());
    axis.x=200;axis.step=4;
    session.present(&surface,"A",tracks,axis);
    assert(box->isVisible() && box->pos()==QPoint(368,130) && box->size()==QSize(530,115));
    auto *clock=box->findChildren<MarkerBoxControl *>().at(1);
    clock->click();
    assert(!box->isWindow() && box->pos()==QPoint(368,130));
    clock->click();
    box->place(MarkerBox::Placement::Floating);
    const auto floating=box->pos();
    axis.x=180;
    session.present(&surface,"A",tracks,axis);
    assert(box->isWindow() && box->pos()==floating);
    box->place(MarkerBox::Placement::Docked);
    assert(!box->isWindow() && box->x()==470);
    box->selectField("Notes",false);
    assert(!text->toPlainText().contains("WWW") && !MarkerBoxFields(path).includes("Notes"));
    box->close();
    assert(session.empty());
    box=session.open(anchor,content,Qt::green);
    assert(box && box->x()==180);
    session.relocate(anchor,{"A",{},110});
    session.present(&surface,"A",tracks,axis);
    assert(box->x()==220);
    session.remove(110);
    assert(session.empty());
    auto *first=session.open(anchor,content,Qt::green);
    auto *second=session.open({"A",{},125},content,Qt::red);
    assert(!first->geometry().intersects(second->geometry()));
    assert(second->x()==first->x()+100);
    axis.step=18;
    session.present(&surface,"A",tracks,axis);
    assert(first->y()==second->y());
    assert(session.count()==2);
    QMenu menu;
    session.addManager(menu);
    menu.actions().first()->menu()->actions().last()->trigger();
    assert(session.empty());
    session.open(anchor,content,Qt::green);
    session.present(&surface,"B",tracks,axis);
    assert(session.empty() && !session.open(anchor,content,Qt::green));
    std::puts("PASS: wrapping, independent dimensions, drag pin, pan, zoom, float, dock, reopen and close all.");
}
