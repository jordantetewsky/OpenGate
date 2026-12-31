// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/trackpadtimelinepinch.h"
#include <QApplication>
#include <QVBoxLayout>
#include <cassert>
#include <cstdio>

class WheelReceiver : public QWidget {
public:
    using QWidget::QWidget;
    int events=0;
    QPoint pixels,angle;
    QPointF globalPosition;
    Qt::KeyboardModifiers modifiers;
protected:
    void wheelEvent(QWheelEvent *event) override {
        ++events;pixels=event->pixelDelta();angle=event->angleDelta();
        globalPosition=event->globalPosition();modifiers=event->modifiers();event->accept();
    }
};
class NativeTimeline : public QGraphicsView {
public:
    using QGraphicsView::QGraphicsView;
    int events=0;
    int lastDelta=0;
protected:
    void wheelEvent(QWheelEvent *event) override {
        assert(event->modifiers()==Qt::AltModifier);
        ++events;lastDelta=event->angleDelta().y();event->accept();
    }
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QWidget window;auto *layout=new QVBoxLayout(&window);
    auto *timeline=new QWidget(&window);timeline->setObjectName("frameConformTimelines");
    auto *timelineLayout=new QVBoxLayout(timeline);layout->addWidget(timeline);
    auto *layer=new WheelReceiver(timeline);layer->setObjectName("openGateTimelineContentLayer");timelineLayout->addWidget(layer);
    auto *native=new NativeTimeline(timeline);native->setObjectName("m_TiTimelineView");timelineLayout->addWidget(native);
    auto *other=new WheelReceiver(&window);layout->addWidget(other);
    window.show();app.processEvents();
    QTouchDevice touchpad;touchpad.setType(QTouchDevice::TouchPad);
    Unbound::TrackpadTimelinePinch pinch;
    const auto event=[&](Qt::NativeGestureType type,double value,QWidget *widget) {
        const QPointF global=widget->mapToGlobal(QPoint(6,8));
        return QNativeGestureEvent(type,&touchpad,QPointF(6,8),QPointF(6,8),global,value,0,0);
    };
    auto spread=event(Qt::ZoomNativeGesture,.12,layer);
    assert(!pinch.handle(layer,other,spread,false));assert(layer->events==0);
    assert(!pinch.handle(other,layer,spread,false));assert(other->events==0);
    assert(pinch.handle(layer,layer,spread,false));assert(layer->events==1);
    assert(layer->modifiers==Qt::AltModifier && layer->pixels.y()>0 && layer->angle.y()==layer->pixels.y()*2);
    assert(layer->globalPosition==spread.screenPos());
    auto contract=event(Qt::ZoomNativeGesture,-.12,layer);
    assert(pinch.handle(layer,layer,contract,false));assert(layer->events==2 && layer->pixels.y()<0);
    assert(pinch.handle(layer,layer,spread,true));assert(layer->events==2);
    auto nativeZoom=event(Qt::ZoomNativeGesture,.12,native->viewport());
    assert(pinch.handle(native->viewport(),native,nativeZoom,false));assert(native->events==1 && native->lastDelta>0);
    QWidget editButton(&window);editButton.setObjectName("buttonConformPanel");
    assert(pinch.handle(native->viewport(),&editButton,nativeZoom,false) && native->events==2);
    assert(!pinch.handle(native->viewport(),other,nativeZoom,false) && native->events==2);
    assert(Unbound::TrackpadResolveContext::panelFor(layer)=="timeline");
    QWidget cell;
    QWidget control(&cell);
    for(const auto &name : {"frameConformTimelines","frameAudioPanelMediaPoolContainer",
                            "widgetEditSourcePlayer","widgetEditTimelinePlayer","widgetEditInspector",
                            "frameEditAudioMeter"}) {
        cell.setObjectName(name);
        const auto nativePanel=Unbound::TrackpadResolveContext::panelFor(&control);
        assert(nativePanel!="any");
        cell.setObjectName("unboundGroupCell");
        cell.setProperty("groupPanel",name);
        assert(Unbound::TrackpadResolveContext::panelFor(&control)==nativePanel);
        cell.setProperty("groupPanel",{});
    }
    auto rotate=event(Qt::RotateNativeGesture,.12,layer);
    assert(!pinch.handle(layer,layer,rotate,false));assert(layer->events==2);
    auto end=event(Qt::EndNativeGesture,0,layer);assert(!pinch.handle(layer,layer,end,false));
    auto slight=event(Qt::ZoomNativeGesture,.001,layer);
    assert(pinch.handle(layer,layer,slight,false));assert(layer->events==2);
    for(int i=0;i<4;++i) {
        assert(!pinch.handle(nullptr,layer,slight,false)); // QWindow delivery precedes QWidget.
        assert(pinch.handle(layer,layer,slight,false));
    }
    assert(layer->events==3);
    Unbound::NativeTimelineZoom::Motion dial;
    const auto anchor=layer->mapToGlobal(QPoint(6,8));
    dial.dial(*layer,anchor,8);
    assert(layer->pixels.y()==25 && layer->angle.y()==50 && layer->modifiers==Qt::AltModifier);
    assert(layer->globalPosition==anchor);
    dial.dial(*layer,anchor,-8);
    assert(layer->pixels.y()==-25 && layer->angle.y()==-50);
    dial.dial(*layer,anchor,1);
    dial.reset();
    dial.dial(*layer,anchor,7);
    assert(layer->pixels.y()==21);
    dial.dial(*native->viewport(),native->mapToGlobal(QPoint(6,8)),8);
    assert(native->lastDelta==50);
    std::puts("PASS focused native and scaled Timeline pinch, dial zoom, direction, fractional motion and multi-contact exclusion");
}
