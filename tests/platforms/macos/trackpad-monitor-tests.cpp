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
    auto &speed=GestureSpeed::session();
    GestureSpeed::Motion motion;
    assert(speed.mode(3)==Mode::Normal && speed.mode(4)==Mode::Normal);
    for(int n=-120;n<=120;++n)assert(motion.scale(3,n)==n && motion.scale(4,n)==n);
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
    assert(!keys.handle(press,0,"Editing") && !keys.handle(press,3,"Other"));
    assert(keys.handle(overrideEvent,3,"Editing") && speed.mode(3)==Mode::Normal);
    assert(keys.handle(press,3,"Editing") && keys.handle(repeat,3,"Editing"));
    assert(keys.handle(release,0,"Editing") && !keys.handle(press,0,"Editing"));
    assert(speed.mode(3)==Mode::Fast && speed.mode(4)==Mode::Normal && motion.scale(3,3)==6);
    assert(keys.handle(press,3,"Editing") && keys.handle(release,3,"Editing"));
    assert(speed.mode(3)==Mode::Fine);
    assert(motion.scale(3,3)==0 && motion.scale(3,1)==1);
    assert(motion.scale(3,3)==0 && motion.scale(3,-4)==-1);
    motion.reset();
    assert(motion.active()==0 && speed.mode(3)==Mode::Fine);
    QWidget root;root.setObjectName("UiMainWindow");
    Unbound::TrackpadGestureMonitorPanel panel;
    assert(!panel.created() && !Unbound::TrackpadMonitorFeed::observed());
    auto *monitor=panel.ensure(&root);assert(monitor && panel.created() && panel.ensure(&root)==monitor);
    QShowEvent show;QCoreApplication::sendEvent(monitor,&show);
    assert(Unbound::TrackpadMonitorFeed::observed());
    Unbound::TrackpadMonitorFeed::publish({0.5,0.5,3,1,"edit","Native jog"});
    monitor->resize(360,300);
    auto *fine=monitor->findChild<QAbstractButton *>("openGateSpeed3Fine");
    auto *fast=monitor->findChild<QAbstractButton *>("openGateSpeed4Fast");
    assert(fine && fine->isChecked() && fast && !fast->isChecked());
    fast->click();
    assert(fast->isChecked() && fine->isChecked() && speed.mode(4)==Mode::Fast);
    assert(motion.scale(4,1)==1 && motion.scale(4,1)==2);
    assert(keys.handle(press,4,"Editing") && keys.handle(release,0,"Editing"));
    assert(speed.mode(4)==Mode::Fine && !fast->isChecked());
    assert(keys.handle(press,4,"Editing") && keys.handle(release,0,"Editing"));
    assert(speed.mode(4)==Mode::Normal && speed.mode(3)==Mode::Fine);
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
    std::puts("Gesture Monitor lazy creation and show/hide observer lifecycle passed");
}
