// SPDX-License-Identifier: MIT
#pragma once
#include "nativesharedpointerlease.h"
#include "speededitornativeevents.h"
#include <dlfcn.h>

extern "C" void OpenGateSpeedEditorSharedEnqueueEntry(void *,int,int,int);
namespace Unbound {
// Shares the exact enqueue data-slot lease. Observation and the selective wheel
// gate use one forwarding entry; neither owns the other's lifetime.
class SpeedEditorEnqueueLease {
public:
    SpeedEditorEnqueueLease()=default;
    SpeedEditorEnqueueLease(const SpeedEditorEnqueueLease &)=delete;
    SpeedEditorEnqueueLease &operator=(const SpeedEditorEnqueueLease &)=delete;
    using Gate=bool (*)(std::uintptr_t);
    using Listener=void (*)(const MacSpeedEditorEvents::Frame &) noexcept;
    struct Admission {bool ok=false;const char *reason="unsupported-architecture";
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;kern_return_t error=KERN_SUCCESS;};
    Admission acquire() {
#if defined(__aarch64__)
        if(owned)return {true,"enqueue-shared-lease-owned"};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {false,image.status};
        for(const auto &range:std::array<Range,2>{{
            {0x1009b06bcULL,1608,"d6d181dbffe3afd4ea37db27d9378877402d20f93f51876ee45ad1e4833502d8"},
            {0x1014869f4ULL,416,"af7da53adffd54ee77e102e0ebaa423b18f968850ba6b7931070d4d62cefb662"}}}) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(image.slide+range.address,bytes.data(),bytes.size()) ||
                QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)
                return {false,"enqueue-code-mismatch"};
        }
        static const bool pinned=[] {Dl_info info{};return
            dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorSharedEnqueueEntry),&info) && info.dli_fname &&
            dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;}();
        if(!pinned)return {false,"enqueue-code-cannot-be-pinned"};
        auto &events=MacSpeedEditorEvents::state();events.slide=image.slide;
        events.originalEnqueue=image.slide+0x1014869f4ULL;
        const auto result=shared().acquire(image.slide+0x11d328220ULL,image.slide+0x1014869f4ULL,
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorSharedEnqueueEntry));
        owned=result.ok();repair=shared().repairPending();
        return {owned,owned?"enqueue-shared-lease-acquired":"enqueue-shared-lease-failed",result.status,result.error};
#else
        return {};
#endif
    }
    NativePointerLease::Result release() {
        const auto result=shared().release(owned);owned=false;repair=shared().repairPending();return result;
    }
    bool pending() const {return owned || (repair && shared().repairPending());}
    bool hasLease() const {return owned;}
    bool needsProtectionRepair() const {return repair && shared().repairPending();}
    static bool installGate(Gate next) {
        auto expected=Gate{};return gate().compare_exchange_strong(expected,next) || expected==next;
    }
    static bool installListener(Listener next) {
        auto expected=Listener{};return next && (listener().compare_exchange_strong(expected,next) || expected==next);
    }
    static bool suppress(const MacSpeedEditorEvents::Frame &frame,std::uintptr_t slide,Gate predicate) {
        return frame.link-slide==0x1009b0bd4ULL && frame.arguments[1]==557 && frame.arguments[3]==1 &&
            predicate && predicate(frame.preserved[2]);
    }
    static std::uintptr_t route(const MacSpeedEditorEvents::Frame &frame) {
        const auto original=MacSpeedEditorEvents::observe(frame);
        if(const auto observer=listener().load(std::memory_order_acquire))observer(frame);
        if(suppress(frame,MacSpeedEditorEvents::state().slide.load(),gate().load(std::memory_order_acquire)))
            return reinterpret_cast<std::uintptr_t>(&ignore);
        return original;
    }
private:
    friend class SpeedEditorReportRoutingTests;
    struct Range {std::uintptr_t address;int size;const char *hash;};
    bool owned=false,repair=false;
    static void ignore(void *,int,int,int) {}
    static NativeSharedPointerLease &shared(){static auto *value=new NativeSharedPointerLease;return *value;}
    static std::atomic<Listener> &listener(){static auto *value=new std::atomic<Listener>{nullptr};return *value;}
    static std::atomic<Gate> &gate(){static auto *value=new std::atomic<Gate>{nullptr};return *value;}
};
}
#if defined(__aarch64__)
extern "C" __attribute__((used,noinline)) inline std::uintptr_t OpenGateSpeedEditorRouteEnqueue(const Unbound::MacSpeedEditorEvents::Frame *frame) {
    return Unbound::SpeedEditorEnqueueLease::route(*frame);
}
extern "C" __attribute__((naked,used,noinline)) inline void OpenGateSpeedEditorSharedEnqueueEntry(void *,int,int,int) {
    OPENGATE_SPEED_EDITOR_NATIVE_FRAME(OpenGateSpeedEditorRouteEnqueue)
}
#endif
