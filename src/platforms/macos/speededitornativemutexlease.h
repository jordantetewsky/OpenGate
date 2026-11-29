// SPDX-License-Identifier: MIT
#pragma once
#include "nativesharedpointerlease.h"
#include "speededitornativeframe.h"
#include <dlfcn.h>
extern "C" void OpenGateSpeedEditorQueueUnlock(void *);
extern "C" {__attribute__((used)) inline Unbound::MacSpeedEditorNativeFrame::FastPass OpenGateSpeedEditorMutexFastPass;}
namespace Unbound {class SpeedEditorReportRoutingTests;}
namespace Unbound::MacSpeedEditorNativeMutexLease {
// Sole forwarding/lease owner for the shared native nonrecursive-mutex slot.
// Queue identity and mode intention subscribe independently; neither displaces
// the other. Unrelated native unlock calls bypass C++ entirely.
using Frame=MacSpeedEditorNativeFrame::Frame;
using Observer=void (*)(const Frame &) noexcept;
struct State {
    std::atomic<std::uintptr_t> slide{0};std::atomic<unsigned> clients{0};
    std::atomic<Observer> queue{nullptr},mode{nullptr};
};
inline State &state(){static auto *value=new State;return *value;}
inline NativeSharedPointerLease &shared(){static auto *value=new NativeSharedPointerLease;return *value;}
inline bool install(std::atomic<Observer> &slot,Observer next){auto empty=Observer{};return next && (slot.compare_exchange_strong(empty,next) || empty==next);}
inline bool installQueue(Observer next){return install(state().queue,next);}
inline bool installMode(Observer next){return install(state().mode,next);}
inline bool acceptedUnlock(std::uintptr_t slide,std::uintptr_t actual) {
    if(actual==slide+0x1001081ecULL)return true;
#if defined(__aarch64__)
    return state().slide.load()==slide && (state().clients.load() || shared().repairPending()) &&
        actual==reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorQueueUnlock);
#else
    return false;
#endif
}
class Lease {
public:
    struct Result {bool ok=false;const char *reason="unsupported-architecture";};
    Lease()=default;Lease(const Lease &)=delete;Lease &operator=(const Lease &)=delete;
    Result acquire() {
#if defined(__aarch64__)
        if(owned)return {true,""};
        const auto &image=MacNativeImageVerification::supportedImage();if(!image.valid)return {false,image.status};
        QByteArray bytes(28,Qt::Uninitialized);
        if(!MacNativeImageVerification::copyMemory(image.slide+0x1001081ecULL,bytes.data(),bytes.size()) ||
           QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!="919e999abb40dd03cd9526cfae9288659ffc5b8cf554107d0d66762f1f405587")
            return {false,"native-mutex-unlock-code-mismatch"};
        static const bool pinned=[] {Dl_info info{};return dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorQueueUnlock),&info) &&
            info.dli_fname && dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;}();
        if(!pinned)return {false,"native-mutex-code-cannot-be-pinned"};
        if(!OpenGateSpeedEditorMutexFastPass.initialize(image.slide+0x1001081ecULL,
            {image.slide+0x101486b58ULL,image.slide+0x101486b88ULL,image.slide+0x1009b22d4ULL}))
            return {false,"native-mutex-caller-table-mismatch"};
        state().slide=image.slide;
        // Publish ownership before the slot can expose our entry to concurrent
        // strict device guards; retain it until restoration has completed.
        ++state().clients;
        const auto result=shared().acquire(image.slide+0x11d2b9b60ULL,image.slide+0x1001081ecULL,
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorQueueUnlock));
        if(!result.ok()){--state().clients;return {false,"native-mutex-unlock-lease-failed"};}
        owned=true;return {true,""};
#else
        return {};
#endif
    }
    bool release(){const bool wasOwned=owned;const auto result=shared().release(owned);owned=false;
        if(wasOwned)--state().clients;return result.ok();}
    bool acquired()const{return owned;}
    bool pending()const{return owned || shared().repairPending();}
private:
    friend class Unbound::SpeedEditorReportRoutingTests;
    bool owned=false;
};
inline std::uintptr_t route(const Frame &frame) noexcept {
    if(const auto next=state().queue.load(std::memory_order_acquire))next(frame);
    if(const auto next=state().mode.load(std::memory_order_acquire))next(frame);
    return state().slide.load()+0x1001081ecULL;
}
}
#if defined(__aarch64__)
extern "C" __attribute__((used,noinline)) inline std::uintptr_t OpenGateSpeedEditorObserveQueueUnlock(const Unbound::MacSpeedEditorNativeFrame::Frame *frame) noexcept {
    return Unbound::MacSpeedEditorNativeMutexLease::route(*frame);
}
extern "C" __attribute__((naked,used,noinline)) inline void OpenGateSpeedEditorQueueUnlock(void *) {
    OPENGATE_SPEED_EDITOR_NATIVE_FAST_FRAME(OpenGateSpeedEditorMutexFastPass,OpenGateSpeedEditorObserveQueueUnlock)
}
#endif
