// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QPointer>
#include <QTimer>
#include "diagnostics.h"
#include "../platform/nativewindowcontract.h"
namespace Unbound {
// Short, read-only presentation capture. Never forces a native handle, consumes
// an event, or writes panel visibility; Qt paint delivery is not GPU acceptance.
class SourcePresentationTrace : public QObject {
public:
 explicit SourcePresentationTrace(QObject *owner):QObject(owner) {
  qApp->installEventFilter(this);
  finishTimer.setSingleShot(true);finishTimer.setInterval(750);
  connect(&finishTimer,&QTimer::timeout,this,[this]{finish();});
 }
 ~SourcePresentationTrace() override {finish();if(qApp)qApp->removeEventFilter(this);}
 void begin(QWidget *player) {
  if(!player)return;
  finish();source=player;clock.start();++serial;dropped=0;samples={};
  finishTimer.start();record(nullptr,0,"before-native-input");
  const auto token=serial;
  QTimer::singleShot(0,this,[this,token]{if(finishTimer.isActive()&&token==serial)record(nullptr,0,"next-turn");});
 }
protected:
 bool eventFilter(QObject *object,QEvent *event) override {
  if(!source||!finishTimer.isActive())return false;
  auto widget=qobject_cast<QWidget *>(object);if(!widget)return false;
  const auto type=event->type();
  if(type!=QEvent::Show&&type!=QEvent::Hide&&type!=QEvent::Resize&&type!=QEvent::Move&&
     type!=QEvent::ParentChange&&type!=QEvent::WinIdChange&&type!=QEvent::PlatformSurface&&
     type!=QEvent::Paint&&type!=QEvent::UpdateRequest&&type!=QEvent::WindowActivate&&
     type!=QEvent::WindowDeactivate&&type!=QEvent::ZOrderChange)return false;
  if(widget!=source&&!source->isAncestorOf(widget)&&!widget->isAncestorOf(source))return false;
  record(widget,int(type),"before-event-handler");return false;
 }
private:
 void record(QWidget *widget,int type,const QString &phase) {
  if(samples.size()>=256){++dropped;return;}
  QJsonObject sample{{"elapsed_us",double(clock.nsecsElapsed())/1000},{"phase",phase},{"event_type",type}};
  if(widget)sample["widget"]=widgetState(widget,false);
  if(!widget||(widget->isWindow()&&(type==QEvent::WindowActivate||type==QEvent::WindowDeactivate||type==QEvent::ZOrderChange))) {
   sample["source"]=widgetState(source,false);sample["host"]=widgetState(source?source->window():nullptr,false);
   QJsonArray order;for(auto id:nativeOrderedWindowNumbers())order.append(double(id));sample["native_front_to_back"]=order;
   sample["native_key"]=double(nativeKeyWindowNumber());
   QJsonArray identities;
   for(auto top:QApplication::topLevelWidgets())if(top->isVisible()&&top->testAttribute(Qt::WA_WState_Created)&&top->windowHandle())
    identities.append(QJsonObject{{"name",top->objectName()},{"native_id",double(nativeWindowNumber(top))}});
   sample["visible_windows"]=identities;
  }
  samples.append(sample);
 }
 void finish() {
  if(samples.isEmpty())return;
  finishTimer.stop();record(nullptr,0,"capture-end");
  logEvent("source.presentation.gesture",{{"samples",samples},{"dropped",dropped},
   {"scope","Qt events and native window order; not GPU frame acceptance"}});
  samples={};source=nullptr;
 }
 QPointer<QWidget> source;QTimer finishTimer;QElapsedTimer clock;QJsonArray samples;unsigned serial=0;int dropped=0;
};
}
