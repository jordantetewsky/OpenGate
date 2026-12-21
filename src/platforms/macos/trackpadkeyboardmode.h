// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativedispatchcontext.h"
#include "trackpadresolvecontext.h"
#include <QWheelEvent>

namespace Unbound {
// Persistent keyboard-selected search modes for trackpad motion. Ordinary jog
// continues using its existing physical simulation and native delivery.
class TrackpadKeyboardMode {
public:
    enum class Mode { Jog, Shuttle, Scroll };
    Mode mode()const{return selected;}
    bool select(const QString &id) {
        if(id=="jog")selected=Mode::Jog;
        else if(id=="shuttle")selected=Mode::Shuttle;
        else if(id=="scroll")selected=Mode::Scroll;
        else return false;
        return true;
    }
    QString label()const{return selected==Mode::Shuttle?"Shuttle":selected==Mode::Scroll?"Timeline Scroll":"Timeline Jog";}
    bool deliveringWheel()const{return wheelDelivery;}
    QString move(int delta) {
        if(selected==Mode::Shuttle) {
            const int speed=std::clamp(delta*250,-16000,16000);
            const auto error=shuttle(speed);if(error.isEmpty())shuttling=true;
            return error;
        }
        if(selected==Mode::Scroll) {
            auto *surface=timelineViewport(QApplication::widgetAt(QCursor::pos()));
            if(!surface)surface=timelineViewport(QApplication::focusWidget());
            if(!surface)return "Focus the Edit timeline to scroll.";
            const int pixels=std::clamp(-delta*8,-240,240);
            const auto global=QCursor::pos(),local=surface->mapFromGlobal(global);
            QWheelEvent input(local,global,QPoint(pixels,0),QPoint(pixels*2,0),Qt::NoButton,Qt::NoModifier,
                Qt::NoScrollPhase,false,Qt::MouseEventSynthesizedBySystem);
            wheelDelivery=true;QApplication::sendEvent(surface,&input);wheelDelivery=false;
        }
        return {};
    }
    void finish() {if(shuttling){shuttle(0);shuttling=false;}}
private:
    Mode selected=Mode::Jog;
    bool wheelDelivery=false,shuttling=false;
    static QWidget *timelineViewport(QWidget *widget) {
        for(auto *ancestor=widget;ancestor;ancestor=ancestor->parentWidget()) {
            if(ancestor->objectName()=="openGateTimelineContentLayer")return ancestor;
            if(ancestor->objectName()=="m_TiTimelineView")if(auto *view=qobject_cast<QGraphicsView *>(ancestor))return view->viewport();
        }
        return nullptr;
    }
    static QString shuttle(int speed) {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return QString::fromLatin1(image.status);
        const auto context=MacSpeedEditorNativeDispatchContext::resolve(image.slide);
        if(!context.valid || !context.receiver)return context.valid?QString("Native shuttle receiver unavailable."):QString::fromLatin1(context.reason);
        // The native shuttle payload is signed speed in thousandths, selector
        // 598. A trackpad has no persistent physical wheel position; lift
        // returns the speed to zero.
        try {reinterpret_cast<void (*)(void *,int,int,int)>(context.entry)(reinterpret_cast<void *>(context.receiver),598,speed,0);}
        catch(...){return "Native shuttle submission failed.";}
        return {};
    }
};
}
