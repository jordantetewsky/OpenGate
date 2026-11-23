// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QJsonObject>
#include <utility>

namespace Unbound::MacSpeedEditorCloseUpObservation {
// Copies the exact-image CLOSE UP target identities and Cut release context.
// Only the explicitly armed observer calls this reader; it never invokes native
// getters, retains targets, or interprets snapshots as lock/callback traces.
using CopyMemory=bool (*)(std::uintptr_t,void *,std::size_t);
struct Target {
    std::uintptr_t control=0,object=0,vtable=0,slot270=0,slot278=0;
    unsigned char invalid=0;
    bool available=false,live=false,slotsAvailable=false;
};
struct Snapshot {
    Target selected,source;
    std::uintptr_t cut=0,cutVtable=0,timelineControl=0,timelineOwner=0,timeline=0,timelineChild=0;
    int mode=-1,timelineReferences=0;
    unsigned char uiOwned=0,previewFlag=0,alternatePreviewFlag=0;
    bool available=false,cutAvailable=false,timelineAvailable=false;
};
template<class T> inline bool read(CopyMemory copy,std::uintptr_t address,T &value) {
    return address && copy(address,&value,sizeof(value));
}
inline Target target(std::uintptr_t field,bool selected,CopyMemory copy) {
    Target result;
    if(!read(copy,field,result.control))return result;
    if(!result.control) {result.available=true;return result;}
    if(!read(copy,result.control+0x20,result.invalid))return result;
    if(result.invalid&1) {result.available=true;return result;}
    if(!read(copy,result.control,result.object))return result;
    if(!result.object) {result.available=true;return result;}
    if(!read(copy,result.object,result.vtable))return result;
    result.available=true;result.live=true;
    if(selected)result.slotsAvailable=read(copy,result.vtable+0x270,result.slot270) &&
        read(copy,result.vtable+0x278,result.slot278);
    return result;
}
inline Snapshot snapshot(std::uintptr_t owner,std::uintptr_t slide,
    CopyMemory copy=&MacNativeImageVerification::copyMemory) {
    Snapshot result;if(!owner)return result;
    if(!read(copy,owner+0x60,result.mode) || !read(copy,owner+0x332,result.uiOwned) ||
       !read(copy,owner+0x5c,result.previewFlag) || !read(copy,owner+0x410,result.alternatePreviewFlag))return result;
    result.available=true;
    result.selected=target(owner+0x70,true,copy);
    result.source=target(owner+0xb0,false,copy);
    // 102efacb8 -> 102fa2640: initialized application -> page collection -> Cut.
    std::uintptr_t application=0,pages=0;
    if(!read(copy,slide+0x11df81660ULL,application))return result;
    if(!application) {result.cutAvailable=true;result.timelineAvailable=true;return result;}
    if(!read(copy,application+0x150,pages) || !pages || !read(copy,pages+0x60,result.cut))return result;
    if(!result.cut) {result.cutAvailable=true;result.timelineAvailable=true;return result;}
    if(!read(copy,result.cut,result.cutVtable))return result;
    result.cutAvailable=true;
    // 103ccbe20 -> 103b3ab24 -> 103d1edc8(1). Null is recorded, never called.
    if(!read(copy,result.cut+0x70,result.timelineControl))return result;
    if(!result.timelineControl) {result.timelineAvailable=true;return result;}
    if(!read(copy,result.timelineControl+4,result.timelineReferences))return result;
    if(!result.timelineReferences) {result.timelineAvailable=true;return result;}
    if(!read(copy,result.cut+0x78,result.timelineOwner))return result;
    if(!result.timelineOwner) {result.timelineAvailable=true;return result;}
    if(!read(copy,result.timelineOwner+0x98,result.timeline))return result;
    if(!result.timeline) {result.timelineAvailable=true;return result;}
    result.timelineAvailable=read(copy,result.timeline+8,result.timelineChild);
    return result;
}
inline QString address(std::uintptr_t value) {return QStringLiteral("0x")+QString::number(qulonglong(value),16);}
inline QJsonObject targetJson(const Target &value,std::uintptr_t slide) {
    QJsonObject result{{"available",value.available},{"control",address(value.control)},
        {"invalid",int(value.invalid)},{"live",value.live},{"object",address(value.object)},
        {"vtable",address(value.vtable)},{"slotsAvailable",value.slotsAvailable},
        {"slot270",address(value.slot270)},{"slot278",address(value.slot278)}};
    // These are symbol-resolution candidates, not evidence that a call occurred.
    for(const auto &entry:{std::pair<const char *,std::uintptr_t>{"vtableUnslid",value.vtable},
            {"slot270Unslid",value.slot270},{"slot278Unslid",value.slot278}})
        if(entry.second>=slide+0x100000000ULL && entry.second<slide+0x120000000ULL)
            result.insert(entry.first,address(entry.second-slide));
    return result;
}
inline QJsonObject json(const Snapshot &value,std::uintptr_t slide) {
    QJsonObject result{{"available",value.available}};if(!value.available)return result;
    result.insert("mode",value.mode);result.insert("uiOwnedFlag332",int(value.uiOwned));
    result.insert("previewFlag5c",int(value.previewFlag));result.insert("previewFlag410",int(value.alternatePreviewFlag));
    result.insert("selected70",targetJson(value.selected,slide));result.insert("sourceB0",targetJson(value.source,slide));
    result.insert("cutAvailable",value.cutAvailable);result.insert("cut",address(value.cut));
    result.insert("cutVtable",address(value.cutVtable));result.insert("timelineAvailable",value.timelineAvailable);
    result.insert("timelineControl",address(value.timelineControl));result.insert("timelineReferences",value.timelineReferences);
    result.insert("timelineOwner",address(value.timelineOwner));result.insert("timeline",address(value.timeline));
    result.insert("timelineChild",address(value.timelineChild));return result;
}
}
