// SPDX-License-Identifier: MIT
#include "../../../src/core/trackpadgesturemonitorpanel.h"
#include <QApplication>
#include <QShowEvent>
#include <QHideEvent>
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QMainWindow root;root.setObjectName("UiMainWindow");
    Unbound::TrackpadGestureMonitorPanel panel;
    assert(panel.available() && !panel.visible() && !Unbound::TrackpadMonitorFeed::observed());
    assert(!root.findChild<QDockWidget *>("openGateGestureMonitor"));
    Unbound::TrackpadGestureMonitor monitor(&root);
    QShowEvent show;QCoreApplication::sendEvent(&monitor,&show);
    assert(Unbound::TrackpadMonitorFeed::observed());
    Unbound::TrackpadMonitorFeed::publish({0.5,0.5,3,1,"edit","Native jog"});
    QHideEvent hide;QCoreApplication::sendEvent(&monitor,&hide);
    assert(!Unbound::TrackpadMonitorFeed::observed());
    std::puts("Gesture Monitor lazy creation and show/hide observer lifecycle passed");
}
