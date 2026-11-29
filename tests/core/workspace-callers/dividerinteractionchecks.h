// SPDX-License-Identifier: MIT
#pragma once
#include <QMouseEvent>
#include <QSplitter>
#include <QSet>
namespace OpenGateTest {
class HeaderParentChanges : public QObject {
public:
    explicit HeaderParentChanges(QWidget *root) {
        for(auto widget:root->findChildren<QWidget *>())if(widget->property("openGateChrome").toBool()) {
            watched.insert(widget);widget->installEventFilter(this);
        }
    }
    int changes=0;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(watched.contains(object) && event->type()==QEvent::ParentChange)++changes;
        return false;
    }
private:
    QSet<QObject *> watched;
};
template<class Check>
void continuousDividerChecks(Unbound::NativeWorkspaceBinding &binding,Unbound::NativeArrangement &arrangement,Check check) {
    auto surface=arrangement.surface();
    QSplitter *split=nullptr;
    for(auto candidate:surface->findChildren<QSplitter *>())
        if(!Unbound::dockSectionKey(candidate).isEmpty() && candidate->isVisible()){split=candidate;break;}
    check(split,"assembled arrangement exposes a real divider");if(!split)return;
    HeaderParentChanges headers(surface);
    int geometryChanges=0,fullChanges=0;
    const auto changed=binding.changed,resized=binding.resized;
    binding.changed=[&]{++fullChanges;if(changed)changed();};
    binding.resized=[&]{++geometryChanges;if(resized)resized();};
    auto handle=split->handle(1);const QPoint origin=handle->mapToGlobal(handle->rect().center());
    auto send=[&](QEvent::Type type,QPoint point){
        const bool moving=type==QEvent::MouseMove;
        QMouseEvent event(type,handle->mapFromGlobal(point),point,moving?Qt::NoButton:Qt::LeftButton,
            type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(handle,&event);
    };
    const auto before=split->sizes();
    send(QEvent::MouseButtonPress,origin);
    for(int i=1;i<=12;++i)send(QEvent::MouseMove,origin+(split->orientation()==Qt::Horizontal?QPoint(i*2,0):QPoint(0,i*2)));
    check(split->sizes()!=before && split->opaqueResize(),"panel contents resize while the divider is held");
    send(QEvent::MouseButtonRelease,origin+(split->orientation()==Qt::Horizontal?QPoint(24,0):QPoint(0,24)));
    check(geometryChanges>0 && fullChanges==0,"divider movement reaches persistence without panel/toggle/target rediscovery");
    check(headers.changes==0,"continuous divider movement never reparents header controls");
    binding.changed=changed;binding.resized=resized;
}
}
