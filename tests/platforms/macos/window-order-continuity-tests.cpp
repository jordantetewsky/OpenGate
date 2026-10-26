// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QWidget>
#include <QMouseEvent>
#include <QElapsedTimer>
#include <QThread>
#include <cstdio>
#include "nativechrome.h"
#include "windowhierarchy.h"
class NativePressReceiver : public QWidget {
public:
 int presses=0;
 bool event(QEvent *event) override {
  if(event->type()==QEvent::MouseButtonPress)++presses;
  return QWidget::event(event);
 }
};
int main(int argc,char **argv) {
 QApplication app(argc,argv);int failures=0;
 auto check=[&](bool ok,const char *message){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
 auto settle=[] { QElapsedTimer t;t.start();while(t.elapsed()<100){QApplication::processEvents();QThread::msleep(2);} };
 NativePressReceiver main;main.setObjectName("UiMainWindow");main.setGeometry(200,200,640,480);main.show();
 QWidget source(&main,Qt::Tool);source.setObjectName("unboundFloating_widgetEditSourcePlayer");source.setGeometry(300,300,320,240);source.show();Unbound::applyNativeChrome(&source,true);
 QWidget hidden;hidden.setObjectName("unboundFloating_hidden");
 Unbound::activateNativeWindowForTest(&source);settle();
 auto ahead=[](QWidget *front,QWidget *back) {
  const auto order=Unbound::nativeOrderedWindowNumbers();
  const int a=order.indexOf(Unbound::nativeWindowNumber(front)),b=order.indexOf(Unbound::nativeWindowNumber(back));
  return a>=0&&b>=0&&a<b;
 };
 check(ahead(&source,&main),"Source starts visibly above main");
 const auto sourceFrame=source.geometry();const auto key=Unbound::nativeKeyWindowNumber();int steps=0;
 Unbound::observeNativeOrderStepsForTest([&]{++steps;check(ahead(&source,&main),"visible Source remains above main after every native ordering operation");});
 Unbound::orderNativeWindows({&main,&hidden,&source});
 Unbound::observeNativeOrderStepsForTest({});
 check(steps==2,"only visible windows are ordered");
 check(source.geometry()==sourceFrame&&source.isVisible()&&!hidden.isVisible(),"ordering preserves geometry and hidden state");
 check(Unbound::nativeKeyWindowNumber()==key,"ordering preserves Source keyboard focus");
 QWidget workflow;workflow.setGeometry(250,250,340,260);workflow.show();Unbound::activateNativeWindowForTest(&workflow);settle();
 const auto workflowKey=Unbound::nativeKeyWindowNumber();
 Unbound::observeNativeOrderStepsForTest([&]{check(ahead(&workflow,&source)&&ahead(&source,&main),"unmanaged active window remains above the entire workspace at every step");});
 Unbound::orderNativeWindows({&main,&source});Unbound::observeNativeOrderStepsForTest({});
 check(Unbound::nativeKeyWindowNumber()==workflowKey,"unmanaged window keeps keyboard focus");
 workflow.hide();settle();
 Unbound::WindowHierarchy hierarchy(nullptr);
 Unbound::activateNativeWindowForTest(&source);settle();
 std::printf("ACTIVATION initial source_ahead=%d key_is_source=%d\n",ahead(&source,&main),Unbound::nativeKeyWindowNumber()==Unbound::nativeWindowNumber(&source));
 Unbound::activateNativeWindowForTest(&main);
 std::printf("ACTIVATION immediate source_ahead=%d key_is_main=%d\n",ahead(&source,&main),Unbound::nativeKeyWindowNumber()==Unbound::nativeWindowNumber(&main));
 settle();
 std::printf("ACTIVATION settled source_ahead=%d key_is_main=%d\n",ahead(&source,&main),Unbound::nativeKeyWindowNumber()==Unbound::nativeWindowNumber(&main));
 int activationOrderSteps=0;
 Unbound::observeNativeOrderStepsForTest([&]{++activationOrderSteps;});
 QEvent activation(QEvent::WindowActivate);QApplication::sendEvent(&main,&activation);
 check(activationOrderSteps==0,"native activation still queues stacking until activation has completed");
 QMouseEvent press(QEvent::MouseButtonPress,QPointF(5,5),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
 QApplication::sendEvent(&main,&press);
 Unbound::observeNativeOrderStepsForTest({});
 check(activationOrderSteps==2,"pending stack restoration completes during pointer delivery without waiting for another event turn");
 check(main.presses==1,"native pointer press is delivered exactly once");
 check(ahead(&source,&main),"activation leaves the existing Source placement above main");
 if(!failures)std::puts("PASS: native intermediate window order, retained visibility/geometry and external focus");
 return failures?1:0;
}
