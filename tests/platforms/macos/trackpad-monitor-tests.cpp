// SPDX-License-Identifier: MIT
#include "../../../src/core/trackpadgesturemonitorpanel.h"
#include <QApplication>
#include <QShowEvent>
#include <QHideEvent>
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QWidget root;root.setObjectName("UiMainWindow");
    Unbound::TrackpadGestureMonitorPanel panel;
    assert(!panel.created() && !Unbound::TrackpadMonitorFeed::observed());
    auto *monitor=panel.ensure(&root);assert(monitor && panel.created() && panel.ensure(&root)==monitor);
    QShowEvent show;QCoreApplication::sendEvent(monitor,&show);
    assert(Unbound::TrackpadMonitorFeed::observed());
    Unbound::TrackpadMonitorFeed::publish({0.5,0.5,3,1,"edit","Native jog"});
    monitor->resize(360,300);
    Unbound::TrackpadMonitorFeed::Frame pinch{.5,.5,2,0,"edit","Timeline Zoom In",{},0,"pinch out",.1};
    Unbound::TrackpadMonitorFeed::publish(pinch);const auto first=monitor->grab().toImage();
    for(int i=0;i<5;++i)Unbound::TrackpadMonitorFeed::publish(pinch);
    const auto expanded=monitor->grab().toImage();assert(!first.isNull() && first!=expanded);
    pinch.action="Timeline Zoom Out";pinch.gesture="pinch in";pinch.magnification=-.3;
    Unbound::TrackpadMonitorFeed::publish(pinch);assert(monitor->grab().toImage()!=expanded);
    QHideEvent hide;QCoreApplication::sendEvent(monitor,&hide);
    assert(!Unbound::TrackpadMonitorFeed::observed());
    std::puts("Gesture Monitor lazy creation and show/hide observer lifecycle passed");
}
