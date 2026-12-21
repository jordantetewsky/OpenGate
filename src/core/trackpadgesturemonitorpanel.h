// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturemonitor.h"
#include "pagecontext.h"
#include <QDockWidget>
#include <QMainWindow>
#include <QPointer>

namespace Unbound {
// Owns the lazily constructed Qt dock. Uses the host's standard dock area
// where available; a host without QMainWindow can still display it floating.
class TrackpadGestureMonitorPanel {
public:
    ~TrackpadGestureMonitorPanel(){changed={};delete dock;}
    std::function<void(bool)> changed;
    bool available() const{return resolveMainWindow()!=nullptr;}
    bool visible() const{return dock && dock->isVisible();}
    void setVisible(bool value) {
        if(!value){if(dock)dock->hide();return;}
        if(!dock) {
            auto *main=resolveMainWindow();if(!main)return;
            dock=new QDockWidget(QObject::tr("Gesture Monitor"),main);
            dock->setObjectName("openGateGestureMonitor");
            dock->setAllowedAreas(Qt::AllDockWidgetAreas);
            dock->setFeatures(QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);
            dock->setWidget(new TrackpadGestureMonitor(dock));
            QObject::connect(dock,&QDockWidget::visibilityChanged,dock,[this](bool visible){if(changed)changed(visible);});
            if(auto *window=qobject_cast<QMainWindow *>(main))window->addDockWidget(Qt::RightDockWidgetArea,dock);
            else dock->setWindowFlags(Qt::Tool|Qt::WindowCloseButtonHint);
            dock->setFloating(true);dock->resize(320,250);
        }
        dock->show();dock->raise();
    }
private:
    QPointer<QDockWidget> dock;
};
}
