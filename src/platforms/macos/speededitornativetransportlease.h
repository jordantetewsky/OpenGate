// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativetransportdispatch.h"
#include "nativesharedpointerlease.h"

namespace Unbound::MacSpeedEditorNativeTransport {
// Owns the verified native data-slot leases needed for source correspondence.
// Native callbacks and delivery scheduling live in their respective modules.
class Lease {
public:
    struct Result {bool ok=false;const char *reason="unsupported-architecture";};
    Lease()=default;~Lease(){release();}Lease(const Lease &)=delete;Lease &operator=(const Lease &)=delete;
    Result acquire() {
#if defined(__aarch64__)
        if(active)return {true,"native-transport-already-owned"};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {false,image.status};
        if(!codeMatches(image.slide))return {false,"native-transport-code-mismatch"};
        if(!MacSpeedEditorNativeTransportDispatch::install())return {false,"native-transport-subscriber-conflict"};
        static const bool pinned=[] {Dl_info info{};return
            dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorTransportCustom),&info) && info.dli_fname &&
            dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;}();
        if(!pinned)return {false,"native-transport-code-cannot-be-pinned"};
        const auto post=reinterpret_cast<std::uintptr_t>(dlsym(RTLD_DEFAULT,"_ZN16QCoreApplication9postEventEP7QObjectP6QEventi"));
        if(!post)return {false,"native-transport-post-unavailable"};
        if(!OpenGateSpeedEditorTransportPostFastPass.initialize(post,{image.slide+0x102d077c0ULL,image.slide+0x102d03074ULL}))
            return {false,"native-transport-post-caller-table-mismatch"};
        auto &state=MacSpeedEditorNativeTransportDispatch::state();
        state.slide=image.slide;state.post=post;state.customEvent=image.slide+0x102d18facULL;
        state.eventDestroy=image.slide+0x102d1a6f4ULL;state.eventDelete=image.slide+0x102d1a6f8ULL;
        state.ownerDestroy=image.slide+0x101486368ULL;state.ownerDelete=image.slide+0x10148636cULL;
        const std::array<Entry,6> entries{{
            {image.slide+0x11d29bee8ULL,post,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorTransportPost)},
            {image.slide+0x11d3bfaa0ULL,state.customEvent,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorTransportCustom)},
            {image.slide+0x11d3d5038ULL,state.eventDestroy,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorTransportEventDestroy)},
            {image.slide+0x11d3d5040ULL,state.eventDelete,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorTransportEventDelete)},
            {image.slide+0x11d3281d0ULL,state.ownerDestroy,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorTransportOwnerDestroy)},
            {image.slide+0x11d3281d8ULL,state.ownerDelete,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorTransportOwnerDelete)}
        }};
        for(std::size_t i=0;i<entries.size();++i) {
            const auto &entry=entries[i];const auto result=sharedSlots()[i].acquire(entry.slot,entry.original,entry.replacement);
            owned[i]=result.ok();if(!owned[i]){release();return {false,"native-transport-slot-unavailable"};}
        }
        const auto consumerResult=consumer.acquire();
        if(!consumerResult.ok){release();return {false,consumerResult.reason};}
        const auto enqueueResult=enqueue.acquire();
        if(!enqueueResult.ok){release();return {false,enqueueResult.reason};}
        const auto nodeResult=nodes.acquire();
        if(!nodeResult.ok){release();return {false,nodeResult.reason};}
        active=true;return {true,"native-transport-acquired"};
#else
        return {};
#endif
    }
    void release() {
        active=false;nodes.release();enqueue.release();consumer.release();
        for(std::size_t i=owned.size();i>0;--i){sharedSlots()[i-1].release(owned[i-1]);owned[i-1]=false;}
    }
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x102d06018ULL,61036,"47c0b5a50a87d8f617065a49652fd2b4d4478b27d1a21ad2d8f3c2df530f1522"},
            {0x102d02d94ULL,3588,"413926308261ff9bfbaef75a232733175bd7743410e7a9c244c8207dbd5f7255"},
            {0x102d0434cULL,132,"aab3f8ac05e1b89c1ed96af4caeff690d159081221cad27956e6fb520a47e8e5"},
            {0x102d18facULL,3536,"ac0cdd95af0d522f98b3ca3e7258573baeb09e53179f8c854b9205e04192cca9"},
            {0x102d1a6f4ULL,4,"eaac33f0b2ee4d7a833d4ab514deaf3eee425061bc00712dc0bc54d47d73c98b"},
            {0x102d1a6f8ULL,20,"d0efe425c7de12794e40ce86be53d26214764f43412af45641377f9dac0c68a9"},
            {0x101486368ULL,4,"502865cfd1a854269a0bc3bb3836185a3ea26a8fca0d505c5a5a78ef6d358bb8"},
            {0x10148636cULL,20,"9d4170fd79c11c54c686ee9b50024f210472d5934f4b944ae695272fa0f957a9"},
            {0x10852ac98ULL,12,"ffa412263d9c03d7e5ab10abd39a44558f09c00b8c6746620b196860314922b8"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
private:
    struct Entry {std::uintptr_t slot,original,replacement;};
    bool active=false;std::array<bool,6> owned{};
    SpeedEditorConsumerLease consumer;SpeedEditorEnqueueLease enqueue;MacSpeedEditorNativeNodeOwnership::Lease nodes;
    static std::array<NativeSharedPointerLease,6> &sharedSlots(){static auto *value=new std::array<NativeSharedPointerLease,6>;return *value;}
};
}
