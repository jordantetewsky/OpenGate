// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittiming.h"
#include "nativemarkerproject.h"
#include "../../core/timelinestacklayout.h"
#include <QAbstractButton>
#include <QTabBar>
#include <cstring>

namespace Unbound {
// Resolve 21.1.1 ARM64. The native tab menu and OnTabMenuChanged use the
// same timeline vector (0x105825644, 0x105825868). A tab index is unrelated
// to that menu index. Read the live handles and let Resolve own the views.
class NativeTimelineTabs {
public:
    explicit NativeTimelineTabs(TimelineStackLayout &layout):layout(layout) {}
    bool canSplit(QTabBar *bar,int index) const {
        return bar && bar->count()>1 && addButton(sequence(tabObject(bar,index)),bar);
    }
    static QUuid identity(QWidget *pane) {
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views.size()==1?NativeEditTiming::sequenceId(views.first()):QUuid{};
    }
    void split(QTabBar *bar,int index,QWidget *anchor,DropPlacement edge) {
        const auto tab=tabObject(bar,index);
        const auto id=sequence(tab);
        if(id.isNull() || !bar || bar->count()<2 || !anchor)return;
        start(id,bar,tab,anchor,edge);
    }
    void restore() {
        if(pending || attempted==layout.project() || !layout.owner())return;
        const auto missing=layout.missing();
        if(missing.isEmpty())return;
        const auto options=choices();
        for(const auto &id:missing)if(!options.contains(id))return;
        start(missing.first(),nullptr,nullptr,nullptr,DropPlacement::None);
        if(pending)attempted=layout.project();
    }
    // Called after native widget construction, never on mouse movement.
    bool settle() {
        if(!pending)return false;
        auto &job=*pending;
        auto *owner=layout.owner();
        if(!owner || job.owner!=owner || job.project!=layout.project() ||
           job.project!=MacNativeMarkerProject::current()) {
            pending.reset();
            return false;
        }
        if(!job.created) {
            for(int i=0;i<owner->count();++i) {
                auto *view=owner->widget(i);
                if(job.previous.contains(view))continue;
                if(job.created){pending.reset();return false;}
                job.created=view;
            }
        }
        if(!job.created || !job.created->isVisible())return false;
        const auto current=identity(job.created);
        if(current!=job.id && !job.selected) {
            const auto index=choices().value(job.id,-1);
            auto *bar=job.created->findChild<QTabBar *>("UiQEditStackedTimelineActiveTabBar");
            if(!bar)bar=job.created->findChild<QTabBar *>();
            auto *tab=bar && bar->count()==1?tabObject(bar,0):nullptr;
            if(!tab || index<0 || !job.created->isVisible())return false;
            job.selected=true;
            QMetaObject::invokeMethod(tab,"MenuChanged",Qt::DirectConnection,Q_ARG(int,index));
            return true;
        }
        if(current!=job.id)return false;
        auto done=std::move(*pending);
        pending.reset();
        if(done.edge==DropPlacement::None) {
            attempted={};
            return true;
        }
        if(!done.anchor || !done.bar || !done.tab || done.bar->count()<2 || sequence(done.tab)!=done.id)return false;
        for(int i=0;i<done.bar->count();++i) {
            if(tabObject(done.bar,i)!=done.tab)continue;
            if(!layout.place(done.created,done.anchor,done.edge))return false;
            // Close only the original tab, after the second scene is verified.
            if(done.bar && done.created && identity(done.created)==done.id && tabObject(done.bar,i)==done.tab)
                done.bar->tabCloseRequested(i);
            return true;
        }
        return false;
    }
    void cancel() {pending.reset();}
    void expire() {
        if(!pending)return;
        auto job=std::move(*pending);
        pending.reset();
        // Only remove the empty pane introduced by this request. A user can
        // select a different sequence while the host is still loading.
        if(!job.created || job.owner!=layout.owner() || job.project!=layout.project() ||
           !identity(job.created).isNull())return;
        auto *close=job.created->findChild<QAbstractButton *>("btnCloseTimelineView");
        if(close && close->isVisible() && close->isEnabled())close->click();
    }
    bool busy() const {return pending.has_value();}
private:
    struct Job {
        QPointer<QSplitter> owner;
        QUuid project,id;
        QPointer<QTabBar> bar;
        QPointer<QObject> tab;
        QPointer<QWidget> anchor,created;
        DropPlacement edge;
        QSet<QWidget *> previous;
        bool selected=false;
    };
    TimelineStackLayout &layout;
    QUuid attempted;
    std::optional<Job> pending;
    static QObject *tabObject(QTabBar *bar,int index) {
        if(!bar || index<0 || index>=bar->count())return nullptr;
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return nullptr;
        const auto data=bar->tabData(index);
        if(qstrcmp(data.typeName(),"UiTiSequenceTab*") || QMetaType::sizeOf(data.userType())!=sizeof(QObject *))return nullptr;
        QObject *object=nullptr;
        std::memcpy(&object,data.constData(),sizeof(object));
        if(MacNativeActiveTimeline::pointerAt(quintptr(object))!=image.slide+0x11d3cffc8ULL)return nullptr;
        return object->inherits("UiTiSequenceTab")?object:nullptr;
    }
    static QUuid sequence(QObject *tab) {
        using namespace MacNativeActiveTimeline;
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!tab || !image.valid)return {};
        const auto model=weakTarget(pointerAt(quintptr(tab)+0x10));
        if(pointerAt(model)!=image.slide+MacNativeImageVerification::documentSequenceVtable)return {};
        return QUuid(reinterpret_cast<QObject *>(model)->property("UniqueSequenceId").toString());
    }
    static QHash<QUuid,int> choices() {
        using namespace MacNativeActiveTimeline;
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {};
        const auto list=image.slide+0x11df829a0ULL;
        const auto begin=pointerAt(list),end=pointerAt(list+8);
        if(!begin || end<begin || (end-begin)%8 || end-begin>65536)return {};
        QHash<QUuid,int> result;
        for(auto slot=begin;slot<end;slot+=8) {
            const auto timeline=weakTarget(pointerAt(slot));
            if(pointerAt(timeline)!=image.slide+0x11d2da0c8ULL)continue;
            const auto model=weakTarget(pointerAt(timeline+0x118));
            if(pointerAt(model)!=image.slide+MacNativeImageVerification::documentSequenceVtable)continue;
            const auto id=QUuid(reinterpret_cast<QObject *>(model)->property("UniqueSequenceId").toString());
            if(id.isNull())continue;
            if(result.contains(id))return {};
            result.insert(id,int((slot-begin)/8));
        }
        return result;
    }
    QAbstractButton *addButton(QUuid id,QTabBar *bar) const {
        auto *owner=layout.owner();
        if(id.isNull() || pending || !owner || !owner->isVisible() || layout.project().isNull() ||
           MacNativeMarkerProject::current()!=layout.project() || !choices().contains(id))return nullptr;
        auto *add=owner->findChild<QAbstractButton *>("btnAddNewTimelineView");
        if(!add || !add->isEnabled() || !add->isVisible())return nullptr;
        for(int i=0;i<owner->count();++i) {
            auto *view=owner->widget(i);
            if(identity(view)==id && (!bar || !view->isAncestorOf(bar)))return nullptr;
        }
        return add;
    }
    void start(QUuid id,QTabBar *bar,QObject *tab,QWidget *anchor,DropPlacement edge) {
        auto *add=addButton(id,bar);
        if(!add)return;
        auto *owner=layout.owner();
        Job job{owner,layout.project(),id,bar,tab,anchor,nullptr,edge,{}};
        for(int i=0;i<owner->count();++i)job.previous.insert(owner->widget(i));
        pending=std::move(job);
        add->click();
    }
};
}
