// SPDX-License-Identifier: MIT
#pragma once
#include <map>
#include <vector>
#include <cstring>

namespace CloseUpObservationChecks {
struct Memory {
    std::map<std::uintptr_t,std::vector<unsigned char>> regions;
    unsigned reads=0;
    void region(std::uintptr_t address,std::size_t size) {regions[address].resize(size);}
    template<class T> void put(std::uintptr_t address,T value) {
        auto entry=regions.upper_bound(address);assert(entry!=regions.begin());--entry;
        const auto offset=address-entry->first;assert(offset+sizeof(value)<=entry->second.size());
        std::memcpy(entry->second.data()+offset,&value,sizeof(value));
    }
    bool copy(std::uintptr_t address,void *out,std::size_t size) {
        ++reads;auto entry=regions.upper_bound(address);if(entry==regions.begin())return false;--entry;
        const auto offset=address-entry->first;
        if(offset>entry->second.size() || size>entry->second.size()-offset)return false;
        std::memcpy(out,entry->second.data()+offset,size);return true;
    }
};
inline Memory *current=nullptr;
inline bool copy(std::uintptr_t address,void *out,std::size_t size) {return current->copy(address,out,size);}
inline void run() {
    using namespace Unbound::MacSpeedEditorCloseUpObservation;
    Memory memory;current=&memory;
    constexpr std::uintptr_t owner=0x2000,selected=0x3000,object=0x4000,source=0x5000,
        sourceObject=0x6000,application=0x7000,pages=0x8000,cut=0x9000,
        timelineControl=0xa000,timelineOwner=0xb000,timeline=0xc000,vtable=0x100200000ULL;
    memory.region(owner,0x420);memory.region(selected,0x28);memory.region(object,8);
    memory.region(source,0x28);memory.region(sourceObject,8);memory.region(vtable,0x280);
    memory.region(0x11df81660ULL,8);memory.region(application,0x158);memory.region(pages,0x68);
    memory.region(cut,0x80);memory.region(timelineControl,8);memory.region(timelineOwner,0xa0);memory.region(timeline,0x10);
    memory.put(owner+0x60,7);memory.put(owner+0x332,(unsigned char)1);
    memory.put(owner+0x70,selected);memory.put(owner+0xb0,source);memory.put(selected,object);
    memory.put(source,sourceObject);memory.put(object,vtable);memory.put(sourceObject,vtable);
    memory.put(vtable+0x270,std::uintptr_t(0x104000100ULL));memory.put(vtable+0x278,std::uintptr_t(0x104000200ULL));
    memory.put(0x11df81660ULL,application);memory.put(application+0x150,pages);memory.put(pages+0x60,cut);
    memory.put(cut,vtable);memory.put(cut+0x70,timelineControl);memory.put(cut+0x78,timelineOwner);
    memory.put(timelineControl+4,1);memory.put(timelineOwner+0x98,timeline);memory.put(timeline+8,std::uintptr_t(0xd000));
    auto value=snapshot(owner,0,&copy);
    assert(value.available && value.mode==7 && value.uiOwned==1 && value.selected.live && value.source.live);
    assert(value.selected.slotsAvailable && value.selected.slot270==0x104000100ULL && value.selected.slot278==0x104000200ULL);
    assert(value.cutAvailable && value.timelineAvailable && value.timeline==timeline && value.timelineChild==0xd000);
    assert(json(value,0)["selected70"].toObject()["slot278Unslid"]=="0x104000200");
    // Native invalidation bit excludes the pointee, even if its stale address is readable.
    memory.put(selected+0x20,(unsigned char)1);memory.regions.erase(object);
    value=snapshot(owner,0,&copy);assert(value.selected.available && !value.selected.live && value.selected.object==0);
    // A missing timeline is distinct from a failed memory read, and does not hide UI ownership.
    memory.put(timelineOwner+0x98,std::uintptr_t(0));value=snapshot(owner,0,&copy);
    assert(value.timelineAvailable && !value.timeline && value.uiOwned==1);
    memory.put(timelineControl+4,0);memory.regions.erase(timelineOwner);value=snapshot(owner,0,&copy);
    assert(value.timelineAvailable && !value.timelineOwner && !value.timeline);
    memory.put(timelineControl+4,1);value=snapshot(owner,0,&copy);assert(!value.timelineAvailable);
    memory.put(owner+0x332,(unsigned char)0);memory.put(owner+0x70,std::uintptr_t(0));
    value=snapshot(owner,0,&copy);assert(value.available && !value.uiOwned && value.selected.available && !value.selected.control);
    const auto reads=memory.reads;assert(!snapshot(0,0,&copy).available && memory.reads==reads);
    assert(!snapshot(0xe000,0,&copy).available);
    current=nullptr;
}
}
