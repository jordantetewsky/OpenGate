// SPDX-License-Identifier: MIT
#include "../../../src/core/trackpadgesturemonitorpanel.h"
#include <QApplication>
#include <QTemporaryDir>
#include "../../../src/core/gesturespeedshortcut.h"
#include <QShowEvent>
#include <QHideEvent>
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    using namespace Unbound;
    using Mode=GestureSpeed::Mode;
    using Action=GestureSpeed::Action;
    auto &speed=GestureSpeed::session();
    GestureSpeed::Motion motion;
    assert(speed.mode(Action::Jog)==Mode::Normal && speed.mode(Action::Drag)==Mode::Normal);
    for(int n=-120;n<=120;++n)assert(motion.scale(Action::Jog,n)==n && motion.scale(Action::Drag,n)==n);
    QTemporaryDir tmp;
    const auto path=tmp.filePath("keys.json");
    GestureSpeedShortcut keys(path);
    assert(keys.save("Editing",QKeySequence(Qt::Key_B)));
    assert(GestureSpeedShortcut(path).key("Editing")==QKeySequence(Qt::Key_B));
    assert(keys.key("Other").isEmpty());
    QKeyEvent press(QEvent::KeyPress,Qt::Key_B,Qt::NoModifier);
    QKeyEvent repeat(QEvent::KeyPress,Qt::Key_B,Qt::NoModifier,"b",true);
    QKeyEvent release(QEvent::KeyRelease,Qt::Key_B,Qt::NoModifier);
    QKeyEvent overrideEvent(QEvent::ShortcutOverride,Qt::Key_B,Qt::NoModifier);
    assert(!keys.handle(press,Action::None,"Editing") && !keys.handle(press,Action::Jog,"Other"));
    assert(keys.handle(overrideEvent,Action::Jog,"Editing") && speed.mode(Action::Jog)==Mode::Normal);
    assert(keys.handle(press,Action::Jog,"Editing") && keys.handle(repeat,Action::Jog,"Editing"));
    assert(keys.handle(release,Action::None,"Editing") && !keys.handle(press,Action::None,"Editing"));
    assert(speed.mode(Action::Jog)==Mode::Fast && speed.mode(Action::Drag)==Mode::Normal && motion.scale(Action::Jog,3)==6);
    assert(keys.handle(press,Action::Jog,"Editing") && keys.handle(release,Action::Jog,"Editing"));
    assert(speed.mode(Action::Jog)==Mode::Fine);
    assert(motion.scale(Action::Jog,3)==0 && motion.scale(Action::Jog,1)==1);
    assert(motion.scale(Action::Jog,3)==0 && motion.scale(Action::Jog,-4)==-1);
    motion.reset();
    assert(motion.active()==Action::None && speed.mode(Action::Jog)==Mode::Fine);
    QWidget root;root.setObjectName("UiMainWindow");
    Unbound::TrackpadGestureMonitorPanel panel;
    assert(!panel.created() && !Unbound::TrackpadMonitorFeed::observed());
    auto *monitor=panel.ensure(&root);assert(monitor && panel.created() && panel.ensure(&root)==monitor);
    QShowEvent show;QCoreApplication::sendEvent(monitor,&show);
    assert(Unbound::TrackpadMonitorFeed::observed());
    Unbound::TrackpadMonitorFeed::publish({0.5,0.5,3,1,"edit","Native jog"});
    monitor->resize(360,300);
    auto *fine=monitor->findChild<QAbstractButton *>("openGateSpeedJogFine");
    auto *fast=monitor->findChild<QAbstractButton *>("openGateSpeedDragFast");
    monitor->resize(270,300);
    monitor->grab();
    for(auto *label:fine->parentWidget()->findChildren<QLabel *>())
        assert(label->width()>=label->fontMetrics().horizontalAdvance(label->text()));
    assert(fine->parentWidget()->rect().contains(fast->geometry()));
    monitor->resize(360,300);
    assert(fine && fine->isChecked() && fast && !fast->isChecked());
    fast->click();
    assert(fast->isChecked() && fine->isChecked() && speed.mode(Action::Drag)==Mode::Fast);
    assert(motion.scale(Action::Drag,1)==1 && motion.scale(Action::Drag,1)==2);
    assert(keys.handle(press,Action::Drag,"Editing") && keys.handle(release,Action::None,"Editing"));
    assert(speed.mode(Action::Drag)==Mode::Fine && !fast->isChecked());
    assert(keys.handle(press,Action::Drag,"Editing") && keys.handle(release,Action::None,"Editing"));
    assert(speed.mode(Action::Drag)==Mode::Normal && speed.mode(Action::Jog)==Mode::Fine);
    Unbound::TrackpadMonitorFeed::Frame pinch{.5,.5,2,0,"edit","Timeline Zoom In",{},0,"pinch out",.1};
    Unbound::TrackpadMonitorFeed::publish(pinch);const auto first=monitor->grab().toImage();
    for(int i=0;i<5;++i)Unbound::TrackpadMonitorFeed::publish(pinch);
    const auto expanded=monitor->grab().toImage();assert(!first.isNull() && first!=expanded);
    pinch.action="Timeline Zoom Out";pinch.gesture="pinch in";pinch.magnification=-.3;
    Unbound::TrackpadMonitorFeed::publish(pinch);assert(monitor->grab().toImage()!=expanded);
    Unbound::TrackpadMonitorFeed::Frame flick{.5,.5,0,3,"edit","Timeline Jog",{},0,"clockwise rotation"};flick.coasting=true;
    Unbound::TrackpadMonitorFeed::publish(flick);const auto coastFirst=monitor->grab().toImage();
    flick.delta=1;Unbound::TrackpadMonitorFeed::publish(flick);const auto coastLast=monitor->grab().toImage();assert(coastFirst!=coastLast);
    // A contact that brakes the flick has no jog increments and keeps the last wheel phase.
    Unbound::TrackpadMonitorFeed::publish({.5,.5,3,0,"edit",{}, {},0});const auto stopped=monitor->grab().toImage();
    assert(!stopped.isNull());
    // The canvas occupies the content viewport in both tall floating and
    // wide docked panels. No fixed aspect ratio may introduce empty bands.
    for(const auto size:{QSize(600,680),QSize(1150,350),QSize(380,520)}){
        monitor->resize(size);
        const auto rendered=monitor->grab().toImage();
        assert(!rendered.isNull());
        const auto ratio=rendered.devicePixelRatio();
        const auto pixel=[&](int x,int y){return rendered.pixelColor(qRound(x*ratio),qRound(y*ratio));};
        const QColor canvas(19,23,27);
        assert(pixel(15,40)==canvas);
        assert(pixel(size.width()-15,size.height()-165)==canvas);
    }
    const auto selection=[&](const QString &command,double progress) {
        QImage image(400,200,QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        QPainter painter(&image);
        TrackpadGestureArt::draw(painter,image.rect(),command,progress*6.283185307179586);
        painter.end();
        return image;
    };
    const auto before=selection("Forward on All Tracks",0);
    const auto forward=selection("Forward on All Tracks",1);
    const auto backward=selection("Backward on All Tracks",1);
    assert(forward.pixel(225,100)!=before.pixel(225,100) && forward.pixel(175,100)==before.pixel(175,100));
    assert(backward.pixel(225,100)==before.pixel(225,100) && backward.pixel(175,100)!=before.pixel(175,100));
    assert(forward.pixel(200,100)==backward.pixel(200,100));
    // Temporary hiding during layout transfer must preserve the sticky tool.
    Unbound::TrackpadMonitorFeed::publish({});
    const auto remembered=monitor->grab().toImage();
    QHideEvent hide;QCoreApplication::sendEvent(monitor,&hide);
    assert(!Unbound::TrackpadMonitorFeed::observed());
    QCoreApplication::sendEvent(monitor,&show);
    assert(monitor->grab().toImage()==remembered);
    monitor->findChild<QCheckBox *>()->setChecked(false);
    assert(monitor->grab().toImage()!=remembered);
    QCoreApplication::sendEvent(monitor,&hide);
    std::puts("Input Monitor lazy creation and show/hide observer lifecycle passed");
}
