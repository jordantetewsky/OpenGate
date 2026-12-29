// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittiming.h"
#include "nativemarkerproject.h"
#include <QTabBar>
#include <cstring>

namespace Unbound {
// Resolve's tab menu uses a project-wide list. A strip index and a menu
// index are different. Only accept tab objects from verified native images.
class NativeTimelineTabAccess {
public:
    virtual ~NativeTimelineTabAccess()=default;
    virtual QUuid project() const {return MacNativeMarkerProject::current();}
    virtual QUuid identity(QWidget *pane) const {
        const auto views=pane->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views.size()==1?NativeEditTiming::sequenceId(views.first()):QUuid{};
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
    virtual bool select(QObject *tab,int index) const {
        return QMetaObject::invokeMethod(tab,"MenuChanged",Qt::DirectConnection,Q_ARG(int,index));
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
