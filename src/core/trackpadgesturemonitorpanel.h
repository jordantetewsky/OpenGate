// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturemonitor.h"
#include <QPointer>

namespace Unbound {
// Owns the lazily created monitor content. The existing ManagedPanelSession
// owns floating, grouping, docking, placement and door visibility.
class TrackpadGestureMonitorPanel {
public:
    ~TrackpadGestureMonitorPanel(){delete content;delete parking;}
    static QString id(){return "openGateGestureMonitor";}
    static QString label(){return "Input Monitor";}
    static QString tooltip(){return "Shows Speed Editor and trackpad input and the commands each triggers.";}
    QWidget *ensure(QWidget *page) {
        if(content)return content;
        if(!page)return nullptr;
        parking=new QWidget(page);parking->setObjectName("openGateGestureMonitorParking");parking->hide();
        content=new TrackpadGestureMonitor(parking);content->setObjectName(id());content->resize(320,250);content->hide();
        return content;
    }
    bool created() const{return bool(content);}
private:
    QPointer<QWidget> parking;
    QPointer<TrackpadGestureMonitor> content;
};
}
