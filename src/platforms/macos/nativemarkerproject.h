// SPDX-License-Identifier: MIT
#pragma once
#include "nativeactivetimeline.h"
#include <QUuid>

namespace Unbound::MacNativeMarkerProject {
// Resolve 21.1.1 and 21.2.2. Follow Sm2MpItem::MpFolder to the containing project's
// root bin. A folder's inherited UniqueMediaPoolItemId survives renaming.
inline QUuid rootId(std::uintptr_t item, std::uintptr_t folderTable) {
    using namespace MacNativeActiveTimeline;
    for (int depth=0; depth<128; ++depth) {
        std::uintptr_t link=0;
        if (!copyMemory(item+0x110,&link,sizeof(link))) return {};
        if (!link) {
            if (!depth) return {};
            const auto folder=reinterpret_cast<QObject *>(item);
            return QUuid(folder->property("UniqueMediaPoolItemId").toString());
        }
        item=weakTarget(link);
        if (!item || pointerAt(item)!=folderTable) return {};
    }
    return {};
}

inline QUuid current() {
    using namespace MacNativeActiveTimeline;
    const auto types=MacNativeColorDocumentTypes::resolve();
    if (!types) return {};
    using Layout=MacNativeColorDocumentTypes::Layout;
    const auto folder=types->layout==Layout::Baseline?0x11d2d21b0ULL:
                      types->layout==Layout::Studio2122?0x11d3ec3e8ULL:0;
    if(!folder)return {};
    const auto active=sequence();
    if (!active) return {};
    const auto address=std::uintptr_t(active.data());
    const auto timeline=weakTarget(pointerAt(address+0x1e0));
    if (!timeline || pointerAt(timeline)!=types->slide+types->timelineVtable ||
        weakTarget(pointerAt(timeline+0x118))!=address) return {};
    const auto item=weakTarget(pointerAt(timeline+0x110));
    if (!item || pointerAt(item)!=types->slide+types->timelineItemVtable) return {};
    return rootId(item,types->slide+folder);
}
}
