#include <QApplication>
#include <QPushButton>
#include <cstdio>
#include "../../../src/core/paneltitlegesture.h"
#include "../../../src/core/panelhovertarget.h"
#include "nativepaneltitledrags.h"
#include "nativepaneldecoration.h"
int main(int argc,char **argv){
 QApplication app(argc,argv);QPushButton title("Media Pool");title.setAttribute(Qt::WA_DontShowOnScreen);title.show();app.processEvents();int clicks=0,drags=0;
 QObject::connect(&title,&QPushButton::clicked,[&]{++clicks;});Unbound::PanelTitleGesture gesture(&title,&title,[&](QPoint pointer,QPoint press){if(pointer-press==QPoint(75,0))++drags;});
 auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,pos,title.mapToGlobal(pos),button,buttons,Qt::NoModifier);QApplication::sendEvent(&title,&e);};
 send(QEvent::MouseButtonPress,{5,5},Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,{5,5},Qt::LeftButton,Qt::NoButton);
 if(clicks!=1||drags)return 1;
 send(QEvent::MouseButtonPress,{5,5},Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,{80,5},Qt::NoButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,{80,5},Qt::LeftButton,Qt::NoButton);
 if(clicks!=1||drags!=1||title.isDown())return 2;
 QLabel label("Mixer");label.setAttribute(Qt::WA_DontShowOnScreen);label.resize(400,32);label.show();
 int labelDrags=0;Unbound::PanelTitleGesture labelGesture(&label,&label,[&](QPoint,QPoint){++labelDrags;});
 auto labelEvent=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,pos,label.mapToGlobal(pos),button,buttons,Qt::NoModifier);QApplication::sendEvent(&label,&e);};
 labelEvent(QEvent::MouseButtonPress,{390,15},Qt::LeftButton,Qt::LeftButton);labelEvent(QEvent::MouseMove,{440,15},Qt::NoButton,Qt::LeftButton);labelEvent(QEvent::MouseButtonRelease,{440,15},Qt::LeftButton,Qt::NoButton);
 if(labelDrags)return 3;
 labelEvent(QEvent::MouseButtonPress,{10,15},Qt::LeftButton,Qt::LeftButton);labelEvent(QEvent::MouseMove,{80,15},Qt::NoButton,Qt::LeftButton);labelEvent(QEvent::MouseButtonRelease,{80,15},Qt::LeftButton,Qt::NoButton);
 if(labelDrags!=1)return 4;
 QWidget nested; nested.setAttribute(Qt::WA_DontShowOnScreen);nested.resize(500,300);
 QWidget mixer(&nested);mixer.setObjectName("frameEditAudioMeter");mixer.setGeometry(100,80,300,180);
 QWidget row(&mixer);row.setObjectName("frameMixerMeterTitle");row.setGeometry(0,0,300,32);
 QLabel elided(QString(),&row);elided.setObjectName("lblMixerMeter");elided.setGeometry(0,0,200,32);
 nested.show();mixer.show();row.show();elided.show();app.processEvents();
 int nativeDrags=0;Unbound::NativePanelTitleDrags nativeTitles(&nested);
 nativeTitles.wire(&mixer,"frameEditAudioMeter","Mixer",[&](QPoint point,QPoint press){if(point-press==QPoint(65,0))++nativeDrags;});
 auto nativeEvent=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,pos,elided.mapToGlobal(pos),button,buttons,Qt::NoModifier);QApplication::sendEvent(&elided,&e);};
 nativeEvent(QEvent::MouseButtonPress,{25,15},Qt::LeftButton,Qt::LeftButton);nativeEvent(QEvent::MouseMove,{90,15},Qt::NoButton,Qt::LeftButton);nativeEvent(QEvent::MouseButtonRelease,{90,15},Qt::LeftButton,Qt::NoButton);
 if(nativeDrags!=1)return 5;
 nativeEvent(QEvent::MouseButtonPress,{190,15},Qt::LeftButton,Qt::LeftButton);nativeEvent(QEvent::MouseMove,{250,15},Qt::NoButton,Qt::LeftButton);nativeEvent(QEvent::MouseButtonRelease,{250,15},Qt::LeftButton,Qt::NoButton);
 if(nativeDrags!=1)return 6;
 QList<Unbound::PanelHoverSurface> targets{{1,"Timeline",&nested},{8,"Mixer",&mixer}};
 if(Unbound::panelHoverTarget(&elided,targets)!=8 || Unbound::panelHoverTarget(&nested,targets)!=1 || Unbound::panelHoverTarget(nullptr,targets)!=-1)return 7;
 mixer.hide();if(Unbound::panelHoverTarget(&elided,targets)==8)return 8;
 // Batch the shared toolbar without changing gesture ownership or lazy discovery.
 QWidget toolbar;toolbar.setAttribute(Qt::WA_DontShowOnScreen);toolbar.resize(600,200);
 QPushButton pool("Media Pool",&toolbar),inspector("Inspector",&toolbar);
 pool.setGeometry(0,0,140,30);inspector.setGeometry(150,0,140,30);
 QLabel body("Media Pool",&toolbar);body.setGeometry(0,120,140,30);
 QLabel selectable("Inspector",&toolbar);selectable.setGeometry(300,0,140,30);selectable.setTextInteractionFlags(Qt::TextSelectableByMouse);
 toolbar.show();app.processEvents();
 int poolMoves=0,inspectorMoves=0,poolClicks=0;
 QObject::connect(&pool,&QPushButton::clicked,[&]{++poolClicks;});
 Unbound::NativePanelTitleDrags batch(nullptr);
 QList<Unbound::NativePanelTitleDrags::Title> entries{{"pool","Media Pool",[&](QPoint,QPoint){++poolMoves;}},{"inspector","Inspector",[&](QPoint,QPoint){++inspectorMoves;}}};
 batch.wire(&toolbar,entries);batch.wire(&toolbar,entries);
 if(batch.children().size()!=2)return 9;
 auto input=[&](QWidget *widget,bool drag) {
  QMouseEvent press(QEvent::MouseButtonPress,QPointF(10,15),widget->mapToGlobal({10,15}),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(widget,&press);
  if(drag){QMouseEvent move(QEvent::MouseMove,QPointF(85,15),widget->mapToGlobal({85,15}),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(widget,&move);}
  QMouseEvent release(QEvent::MouseButtonRelease,QPointF(drag?85:10,15),widget->mapToGlobal({drag?85:10,15}),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);QApplication::sendEvent(widget,&release);
 };
 input(&pool,false);input(&pool,true);input(&inspector,true);input(&body,true);input(&selectable,true);
 if(poolClicks!=1||poolMoves!=1||inspectorMoves!=1)return 10;
 QPushButton late("Media Pool",&toolbar);late.setGeometry(450,0,140,30);late.show();batch.wire(&toolbar,entries);input(&late,true);
 if(poolMoves!=2||batch.children().size()!=3)return 11;
 Unbound::NativeUndockButton monitor(&toolbar);monitor.setText("Gesture Monitor");monitor.setGeometry(0,40,140,30);monitor.show();
 int monitorMoves=0,monitorNativeMoves=0,monitorClicks=0;monitor.drag=[&](QPoint){++monitorMoves;};QObject::connect(&monitor,&QToolButton::clicked,[&]{++monitorClicks;});
 batch.wire(&toolbar,{{"monitor","Gesture Monitor",[&](QPoint,QPoint){++monitorNativeMoves;}}});input(&monitor,false);input(&monitor,true);
 if(monitorMoves!=1 || monitorNativeMoves!=0 || monitorClicks!=1)return 12;
 std::puts("PASS: native title click retained; threshold drag dispatches once without an accidental click");return 0;
}
