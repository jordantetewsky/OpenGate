// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittiming.h"
#include "nativemarkerproject.h"
#include <QAbstractButton>
#include <QTabBar>
#include <QSplitter>
#include <cstring>

namespace Unbound {
// Resolve's tab menu uses a project-wide list. A strip index and a menu
// index are different. Only accept tab objects from verified native images.
class NativeTimelineTabAccess {
public:
    virtual ~NativeTimelineTabAccess()=default;
    virtual QUuid project() const {return MacNativeMarkerProject::current();}
    static QTabBar *strip(QWidget *pane) {
        auto *bar=pane->findChild<QTabBar *>("UiQEditStackedTimelineActiveTabBar");
        if(bar)return bar;
        const auto bars=pane->findChildren<QTabBar *>();
        return bars.size()==1?bars.first():nullptr;
    }
    virtual bool program(QWidget *pane) const {
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views.size()==1 && NativeEditTiming::active(views.first());
    }
    virtual std::optional<TimelinePlayhead::Role> role(QWidget *pane) const {
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views.size()==1?NativeEditTiming::role(views.first()):std::nullopt;
    }
    // The native strip emits TabBarClicked(int) to this controller. Its
    // OnTabBarClicked slot validates the tab and emits TabSelected for the
    // owning view. Never assign the global program sequence directly.
    virtual bool activate(QTabBar *bar,int index,const QUuid &id) const {
        if(!bar || !bar->isVisible() || !bar->isEnabled() || !bar->isTabEnabled(index) ||
           id.isNull() || sequence(tabObject(bar,index))!=id)return false;
        QPointer<QObject> target=controller(bar);
        if(!target || target->metaObject()->indexOfMethod("OnTabBarClicked(int)")<0)return false;
        QPointer<QTabBar> strip=bar;
        if(bar->currentIndex()!=index)bar->setCurrentIndex(index);
        if(!target || !strip || strip->currentIndex()!=index || sequence(tabObject(strip,index))!=id)return false;
        return QMetaObject::invokeMethod(target,"OnTabBarClicked",Qt::DirectConnection,Q_ARG(int,index));
    }
    // UiTiTimelineTabBar sends TabBarClose(int) to the native controller.
    // The generic QTabBar signal is a separate path.
    virtual bool closeTab(QTabBar *bar,int index,QObject *expected) const {
        if(!bar || bar->count()<2 || !expected || tabObject(bar,index)!=expected)return false;
        auto *target=controller(bar);
        return target && target->metaObject()->indexOfMethod("OnTabBarClose(int)")>=0 &&
               QMetaObject::invokeMethod(target,"OnTabBarClose",Qt::DirectConnection,Q_ARG(int,index));
    }
    virtual QUuid identity(QWidget *pane) const {
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views.size()==1?NativeEditTiming::sequenceId(views.first()):QUuid{};
    }
    virtual bool empty(QWidget *pane) const {
        auto *bar=strip(pane);
        if(!bar || bar->count()!=1 || !identity(pane).isNull())return false;
        auto *tab=tabObject(bar,0);
        return (!tab || sequence(tab).isNull()) && bar->tabText(0).trimmed()=="Select Timeline";
    }
    virtual QString title(QWidget *pane) const {
        using namespace MacNativeActiveTimeline;
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        const auto image=binding();
        if(!image || views.size()!=1)return {};
        const auto sequence=NativeEditTiming::sequence(views.first());
        if(!sequence)return {};
        const auto model=quintptr(sequence.data());
        const auto timeline=weakTarget(pointerAt(model+0x1e0));
        if(!timeline || pointerAt(timeline)!=image->types.slide+image->types.timelineVtable ||
           weakTarget(pointerAt(timeline+0x118))!=model)return {};
        return reinterpret_cast<QObject *>(timeline)->property("Name").toString();
    }
    virtual bool addTab(QTabBar *bar) const {
        auto *target=controller(bar);
        return target && QMetaObject::invokeMethod(target,"OnAddNewTimelineTab",Qt::DirectConnection);
    }
    // 21.1.1 ARM64. The layout controller's UI object owns the add-view
    // button. Verify that exact object before adjusting its availability.
    virtual bool ownsAddView(QWidget *pane,QAbstractButton *button) const {
        const auto image=binding();
        if(!image || image->types.layout!=MacNativeColorDocumentTypes::Layout::Baseline ||
           !pane || !button || !pane->isAncestorOf(button))return false;
        auto *bar=strip(pane);
        if(!bar || !bar->isVisible() || !bar->isEnabled())return false;
        auto *owner=controller(bar);
        if(!owner)return false;
        using MacNativeActiveTimeline::pointerAt;
        const auto ui=pointerAt(quintptr(owner)+0x30);
        return ui && pointerAt(ui+0x50)==quintptr(button);
    }
    // Follow the same Edit controller as UiTlActAddRemoveTimelineView.
    // A widget name alone cannot establish which layout Resolve measures.
    virtual std::optional<int> nativeViewCount(QSplitter *splitter,QWidget *container,QWidget *toolbar) const {
        using MacNativeActiveTimeline::pointerAt;
        const auto image=binding();
        if(!image || image->types.layout!=MacNativeColorDocumentTypes::Layout::Baseline)return {};
        const auto root=pointerAt(image->types.slide+0x11df81660ULL);
        const auto pages=root?pointerAt(root+0x150):0;
        const auto edit=pages?pointerAt(pages+0x78):0;
        const auto ui=edit?pointerAt(edit+0x50):0;
        if(!ui || pointerAt(ui+0x358)!=quintptr(splitter) ||
           pointerAt(ui+0x1a8)!=quintptr(container) || pointerAt(ui+0x2f8)!=quintptr(toolbar))return {};
        const auto first=pointerAt(edit+0x98),last=pointerAt(edit+0xa0);
        if(!first || last<first || (last-first)%4 || last-first>128)return {};
        return int((last-first)/4);
    }
    virtual bool select(QObject *tab,int index) const {
        return QMetaObject::invokeMethod(tab,"MenuChanged",Qt::DirectConnection,Q_ARG(int,index));
    }
    // Resolve has already opened the sequence. The controller's existing-tab
    // path compares weak handles and selects the match. Its replacement helper
    // assigns the handle and title to the current tab without opening media.
    virtual bool synchronize(QWidget *pane,QTabBar *bar,const QUuid &id,bool alreadyOpen) const {
#if defined(__arm64__)
        using namespace MacNativeActiveTimeline;
        const auto image=binding();
        if(!image || !pane || !bar || !pane->isAncestorOf(bar) || !program(pane) ||
           id.isNull() || identity(pane)!=id)return false;
        auto *target=controller(bar);
        auto *current=tabObject(bar,bar->currentIndex());
        if(!target || !current || !choices().contains(id))return false;
        const auto &types=image->types;
        const auto handle=sequenceHandle(types);
        const auto model=weakTarget(handle,types.expiredMask);
        if(!model || QUuid(reinterpret_cast<QObject *>(model)->property("UniqueSequenceId").toString())!=id)return false;
        if(alreadyOpen) {
            bool found=false;
            for(int i=0;i<bar->count();++i) {
                auto *tab=tabObject(bar,i);
                if(!tab)return false;
                if(pointerAt(quintptr(tab)+0x10)==handle)found=true;
            }
            if(!found)return false;
        } else if(bar->count()!=1)return false;
        const bool baseline=types.layout==MacNativeColorDocumentTypes::Layout::Baseline;
        if(alreadyOpen) {
            const auto address=types.slide+(baseline?0x1030e102cULL:0x103105fc8ULL);
            reinterpret_cast<void(*)(QObject *,const std::uintptr_t *)>(address)(target,&handle);
        } else {
            const auto address=types.slide+(baseline?0x1030dd868ULL:0x103102804ULL);
            reinterpret_cast<void(*)(QObject *,QObject *,const std::uintptr_t *)>(address)(target,current,&handle);
        }
        return true;
#else
        Q_UNUSED(pane);
        Q_UNUSED(bar);
        Q_UNUSED(id);
        Q_UNUSED(alreadyOpen);
        return false;
#endif
    }
    virtual bool loadSource(QObject *tab) const {
#if defined(__arm64__)
        // Same media handle and native action as OnLoadTimelineToSourceViewer.
        // Use the dragged tab's sequence instead of the last context-menu index.
        using namespace MacNativeActiveTimeline;
        const auto image=binding();
        if(!image || sequence(tab).isNull())return false;
        const auto &types=image->types;
        const auto model=weakTarget(pointerAt(quintptr(tab)+0x10));
        const auto timeline=weakTarget(pointerAt(model+0x1e0));
        if(pointerAt(timeline)!=types.slide+types.timelineVtable ||
           weakTarget(pointerAt(timeline+0x118))!=model)return false;
        const auto media=pointerAt(timeline+0x110);
        if(pointerAt(weakTarget(media))!=types.slide+types.timelineItemVtable)return false;
        const auto action=types.layout==MacNativeColorDocumentTypes::Layout::Baseline?0x1058cb554ULL:0x10590dce8ULL;
        reinterpret_cast<void(*)(const std::uintptr_t *)>(types.slide+action)(&media);
        return true;
#else
        Q_UNUSED(tab);
        return false;
#endif
    }
    virtual QObject *tabObject(QTabBar *bar,int index) const {
        if(!bar || index<0 || index>=bar->count())return nullptr;
        const auto image=binding();
        if(!image)return nullptr;
        const auto data=bar->tabData(index);
        if(qstrcmp(data.typeName(),"UiTiSequenceTab*") || QMetaType::sizeOf(data.userType())!=sizeof(QObject *))return nullptr;
        QObject *object=nullptr;
        std::memcpy(&object,data.constData(),sizeof(object));
        if(MacNativeActiveTimeline::pointerAt(quintptr(object))!=image->types.slide+image->tabTable)return nullptr;
        return object->inherits("UiTiSequenceTab")?object:nullptr;
    }
    virtual QUuid sequence(QObject *tab) const {
        using namespace MacNativeActiveTimeline;
        const auto image=binding();
        if(!tab || !image || pointerAt(quintptr(tab))!=image->types.slide+image->tabTable)return {};
        const auto model=weakTarget(pointerAt(quintptr(tab)+0x10));
        if(pointerAt(model)!=image->types.slide+image->types.sequenceVtable)return {};
        return QUuid(reinterpret_cast<QObject *>(model)->property("UniqueSequenceId").toString());
    }
    virtual QHash<QUuid,int> choices() const {
        using namespace MacNativeActiveTimeline;
        const auto image=binding();
        if(!image)return {};
        const auto list=image->types.slide+image->choices;
        const auto begin=pointerAt(list),end=pointerAt(list+8);
        if(!begin || end<begin || (end-begin)%8 || end-begin>65536)return {};
        QHash<QUuid,int> result;
        for(auto slot=begin;slot<end;slot+=8) {
            const auto timeline=weakTarget(pointerAt(slot));
            if(pointerAt(timeline)!=image->types.slide+image->types.timelineVtable)continue;
            const auto model=weakTarget(pointerAt(timeline+0x118));
            if(pointerAt(model)!=image->types.slide+image->types.sequenceVtable)continue;
            const auto id=QUuid(reinterpret_cast<QObject *>(model)->property("UniqueSequenceId").toString());
            if(id.isNull())continue;
            if(result.contains(id))return {};
            result.insert(id,int((slot-begin)/8));
        }
        return result;
    }
private:
    struct Binding {
        MacNativeColorDocumentTypes::Types types;
        std::uintptr_t tabTable,choices,controller;
    };
    static std::optional<Binding> binding() {
        using Layout=MacNativeColorDocumentTypes::Layout;
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types)return {};
        if(types->layout==Layout::Baseline)return Binding{*types,0x11d3cffc8ULL,0x11df829a0ULL,0x11d3d0050ULL};
        if(types->layout==Layout::Studio2122)return Binding{*types,0x11d4ea6a8ULL,0x11e0a3fb0ULL,0x11d4ea730ULL};
        return {};
    }
    static QObject *controller(QTabBar *bar) {
        const auto image=binding();
        if(!image)return nullptr;
        for(auto *parent=bar->parentWidget();parent;parent=parent->parentWidget()) {
            if(MacNativeActiveTimeline::pointerAt(quintptr(parent))==image->types.slide+image->controller &&
               parent->inherits("UiTiLayoutContainerImp") &&
               MacNativeActiveTimeline::pointerAt(quintptr(parent)+0x48)==quintptr(bar))return parent;
        }
        return nullptr;
    }
};
}
