// SPDX-License-Identifier: MIT
#pragma once
#include "nativeactivetimeline.h"
#include "nativeclipcolorrecord.h"
#include "nativefairlightdrawing.h"
#include "nativefairlightclipidentity.h"
#include "../../core/markerpaintstore.h"
#include "../../core/markercolorcommands.h"
#include "../../core/pagecontext.h"
#include <QUuid>

namespace Unbound::MacNativeMarkerIdentity {
// Only read the time and tag of a verified UiTiMarkerItem. These are the
// operands used by Resolve's own marker glyph painter.
inline std::uintptr_t markerTable(MacNativeColorDocumentTypes::Layout layout) {
    using Layout=MacNativeColorDocumentTypes::Layout;
    switch(layout) {
    case Layout::Baseline:return 0x11d474c90;
    case Layout::Studio2122:return 0x11d58f9e8;
    case Layout::Studio2121:return 0x11d55b6c8;
    case Layout::Studio2120:return 0x11d5593f8;
    case Layout::Studio2104:return 0x11b70ad18;
    case Layout::Studio2100:return 0x11b6f48b8;
    case Layout::Beta21:return 0x11b584cb8;
    case Layout::Studio20:return 0x11ce69ca0;
    }
    return 0;
}
inline QString timeline() {
    const auto sequence=MacNativeActiveTimeline::sequence();
    if(!sequence)return {};
    const QUuid id(sequence->property("UniqueSequenceId").toString());
    return id.isNull()?QString{}:id.toString(QUuid::WithoutBraces);
}
struct EditMarker {
    qint64 frame;
    QString color;
};
// The Edit pixmap families have plain, Small, L, R, SmallL and SmallR
// variants. Resolve uses the L/R variants for duration handles.
inline QString pixmapColor(QString tag) {
    tag=tag.section('/',-1).section('.',0,0);
    for(const auto &prefix:QStringList{"MarkerColor_","Marker_","Marker"}) {
        if(!tag.startsWith(prefix))continue;
        tag.remove(0,prefix.size());
        break;
    }
    for(const auto &entry:MarkerColorCommands::stock()) {
        if(!tag.startsWith(entry.first,Qt::CaseInsensitive))continue;
        const auto suffix=tag.mid(entry.first.size()).toLower();
        if(suffix.isEmpty() || suffix=="l" || suffix=="r" || suffix=="small" ||
           suffix=="smalll" || suffix=="smallr")return entry.first;
    }
    return {};
}
// Resolve compares the signed frame at the start of the position pair
// when looking up a marker. The display metric at +0xb0 starts at one
// and can be shared by every marker on the timeline.
inline std::optional<qint64> editFrame(std::uintptr_t address) {
    qint32 frame=0;
    if(!address || !MacNativeImageVerification::copyMemory(address+0x60,&frame,sizeof(frame)))return {};
    return frame;
}
inline std::optional<EditMarker> editMarker(QGraphicsObject *marker) {
    if(!marker || !marker->inherits("UiTiMarkerItem"))return {};
    const auto types=MacNativeColorDocumentTypes::resolve();
    if(!types)return {};
    const auto address=std::uintptr_t(marker);
    if(MacNativeActiveTimeline::pointerAt(address)!=types->slide+markerTable(types->layout))return {};
    const auto frame=editFrame(address);
    if(!frame)return {};
    // Resolve's pixmap lookup takes the bounded byte string at +0x70.
    const auto tag=address+0x70;
    const auto data=MacNativeActiveTimeline::pointerAt(tag);
    quint32 length=0;
    char bytes[128]{};
    if(!data || !MacNativeImageVerification::copyMemory(tag+0x2c,&length,sizeof(length)) ||
       !length || length>sizeof(bytes) || !MacNativeImageVerification::copyMemory(data,bytes,length))
        return EditMarker{*frame,{}};
    return EditMarker{*frame,pixmapColor(QString::fromLatin1(bytes,int(length)))};
}
inline QString clipId(QGraphicsObject *container) {
    const auto clip=MacClipColor::Target::capture(container);
    return clip?clip->id:QString{};
}
// Fairlight stores its current frame and visible interval in PTU. The native
// conversion reads the per-frame scale from the active timebase, including
// fractional frame rates. Offsets are admitted only on matched image pairs.
struct Range {
    qint64 frame=0,first=0,last=0,unit=0;
    double x(qint64 position,int width) const {
        return (double(position)*unit-first)*width/double(last-first);
    }
};
inline std::optional<Range> fairlight(QWidget *view) {
    using namespace MacNativeFairlightColorImage;
    const auto binding=resolve();
    if(!binding || !view || !view->inherits("UiFLTimelineView"))return {};
    std::uintptr_t scale=0;
    switch(binding->kind) {
    case ImageKind::Baseline:scale=0x1e50588;break;
    case ImageKind::Studio2121:
    case ImageKind::Studio2122:scale=0x1e61d88;break;
    case ImageKind::Studio2120:scale=0x1e54d88;break;
    case ImageKind::Studio2100:
    case ImageKind::Studio2104:scale=0x1e3bd88;break;
    case ImageKind::Beta21:scale=0x1e37d68;break;
    default:return {};
    }
    const auto page=resolveMainWindow();
    if(!page || MacNativeFairlightDrawing::timelineView(page)!=view)return {};
    using MacNativeImageVerification::copyMemory;
    const auto address=std::uintptr_t(view);
    Range value;
    qint64 now=0;
    if(!copyMemory(binding->slide+scale+0x48,&value.unit,sizeof(value.unit)) ||
       !copyMemory(address+0x3f0,&now,sizeof(now)) ||
       !copyMemory(address+0x400,&value.first,sizeof(value.first)) ||
       !copyMemory(address+0x408,&value.last,sizeof(value.last)))return {};
    if(value.unit<=0 || value.unit>141120000000LL || value.last<=value.first ||
       value.first< -100000000000000000LL || value.last>100000000000000000LL ||
       now< -100000000000000000LL || now>100000000000000000LL)return {};
    value.frame=qRound64(double(now)/value.unit);
    return value;
}
}
