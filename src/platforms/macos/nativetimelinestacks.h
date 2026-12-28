// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkerproject.h"
#include "../../core/timelinetabdrag.h"
#include <QGraphicsView>
#include <utility>

namespace Unbound {
// The same native stack lives inside Original Edit and the managed Timeline.
// Discover on widget creation/visibility changes. Never inspect paint events.
class NativeTimelineStacks : public QObject {
public:
    explicit NativeTimelineStacks(QObject *parent):QObject(parent) {
        qApp->installEventFilter(this);
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{layout.flush();});
        for(auto *widget:QApplication::allWidgets())if(widget->objectName()=="timelineViewsSplitter")
            attach(qobject_cast<QSplitter *>(widget));
    }
    ~NativeTimelineStacks() override {if(qApp)qApp->removeEventFilter(this);}
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        const auto type=event->type();
        if(type!=QEvent::Show && type!=QEvent::ChildRemoved && type!=QEvent::ChildAdded)return false;
        if(type!=QEvent::Show && object==layout.owner()) {
            schedule(type==QEvent::ChildRemoved);
            return false;
        }
        if(type!=QEvent::Show)return false;
        if(!object->isWidgetType())return false;
        if(object->objectName()=="timelineViewsSplitter")attach(qobject_cast<QSplitter *>(object));
        else if(object->inherits("UiTiTimelineTabBar") || object->objectName()=="m_TiTimelineView") {
            auto *widget=qobject_cast<QWidget *>(object);
            for(auto *parent=widget;parent;parent=parent->parentWidget())
                if(parent->objectName()=="timelineViewsSplitter") {
                    attach(qobject_cast<QSplitter *>(parent));
                    break;
                }
        }
        return false;
    }
private:
    static QUuid identity(QWidget *pane) {
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        if(views.size()!=1 || !views.first()->scene() || !views.first()->scene()->inherits("UiTiSequenceScene"))return {};
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline)return {};
        using namespace MacNativeActiveTimeline;
        const auto handle=pointerAt(quintptr(views.first()->scene())+0x168);
        const auto sequence=weakTarget(handle,types->expiredMask);
        if(!sequence || pointerAt(sequence)!=types->slide+types->sequenceVtable)return {};
        return QUuid(reinterpret_cast<QObject *>(sequence)->property("UniqueSequenceId").toString());
    }
    TimelineStackLayout layout{identity};
    TimelineTabDrag drag{layout};
    QPointer<QSplitter> pending;
    bool queued=false,removedPane=false;
    void attach(QSplitter *splitter) {
        if(!splitter)return;
        pending=splitter;
        schedule(false);
    }
    void schedule(bool removed) {
        removedPane|=removed;
        if(queued)return;
        queued=true;
        QTimer::singleShot(0,this,[this]{
            queued=false;
            const bool removed=std::exchange(removedPane,false);
            if(!pending || !pending->isVisible())return;
            const auto project=MacNativeMarkerProject::current();
            if(project.isNull())return;
            const bool sameOwner=pending==layout.owner();
            layout.attach(pending,project);
            layout.settle(removed && sameOwner);
            for(auto *bar:pending->findChildren<QTabBar *>())
                if(bar->inherits("UiTiTimelineTabBar"))drag.watch(bar);

        });
    }
};
}
