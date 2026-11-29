// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QElapsedTimer>
#include <QThread>
#include "../../../src/core/panelgeometrytransition.h"
namespace OpenGateTest {
class SlowGeometryWidget : public QWidget {
public:int geometryChanges=0;
protected:void resizeEvent(QResizeEvent *) override {
    if(size()!=previous){++geometryChanges;previous=size();}
    QThread::msleep(18);
}
private:QSize previous;
};
template<class Check>
void geometryTransitionChecks(Check check) {
    QWidget host;host.setAttribute(Qt::WA_DontShowOnScreen);host.setGeometry(100,100,400,300);host.show();
    const QRect small=host.geometry(),large(50,50,900,700);
    Unbound::PanelGeometryTransition transition(&host);int completed=0,cancelled=0;
    const auto pump=[](int ms){QElapsedTimer elapsed;elapsed.start();while(elapsed.elapsed()<ms){QApplication::processEvents();QThread::msleep(1);}};
    transition.start(&host,large,[&]{++cancelled;});pump(40);
    check(transition.active() && host.geometry()!=small && host.geometry()!=large,"geometry transition starts moving before its short duration completes");
    const auto intermediate=host.geometry();transition.start(&host,small,[&]{++completed;});
    check(host.geometry()==intermediate,"interrupting a transition starts from its current visible frame without snapping");
    pump(160);
    check(host.geometry()==small && completed==1 && cancelled==0,"reversed transition reaches the exact frame and suppresses stale completion");
    transition.start(&host,large,[&]{++completed;});transition.cancel();pump(150);
    check(host.geometry()==small && completed==1,"cancellation prevents delayed geometry or ownership callbacks");
    transition.start(&host,large,[&]{++completed;},false);
    check(host.geometry()==large && completed==2 && !transition.active(),"nonanimated recovery reaches its exact frame synchronously");
    SlowGeometryWidget slow;slow.setAttribute(Qt::WA_DontShowOnScreen);slow.setGeometry(small);slow.show();
    QApplication::processEvents();slow.geometryChanges=0;
    transition.start(&slow,large);pump(100);
    check(slow.geometry()==large && !transition.active() && slow.geometryChanges<=2,
          "a costly native resize falls back to the destination instead of accumulating slow animation frames");
    auto disposable=new QWidget;disposable->setAttribute(Qt::WA_DontShowOnScreen);disposable->show();
    transition.start(disposable,large);delete disposable;pump(150);
    check(!transition.active(),"destroying a transitioning host safely retires the animation");
}
}
