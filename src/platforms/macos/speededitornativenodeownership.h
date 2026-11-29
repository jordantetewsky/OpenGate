// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorenqueuelease.h"
#include "speededitornativemutexlease.h"
#include "speededitornativemodeintent.h"
#include <functional>

extern "C" void OpenGateSpeedEditorQueueNodeDelete(void *);
extern "C" {__attribute__((used)) inline Unbound::MacSpeedEditorNativeFrame::FastPass OpenGateSpeedEditorNodeDeleteFastPass;}
namespace Unbound::MacSpeedEditorNativeNodeOwnership {
// Identifies actual native queue nodes at lock-owned append and exact removal.
// Does not change queue links/payloads or own physical/context eligibility.
using Frame=MacSpeedEditorNativeFrame::Frame;
using Read=bool (*)(std::uintptr_t,void *,std::size_t);
enum class Removal { Pop, Evicted, Destroyed };
enum class Emission { None, Queued, NativeNoAction, Failed };
struct Observer {
    void (*queued)(std::uint64_t,std::uintptr_t,std::uintptr_t) noexcept=nullptr;
    void (*failed)(std::uint64_t,const char *) noexcept=nullptr;
    void (*removed)(std::uintptr_t,std::uintptr_t,Removal,int *,int *) noexcept=nullptr;
};
struct State {
    std::atomic<std::uintptr_t> slide{0},originalDelete{0};
    std::atomic<const Observer *> observer{nullptr};
};
inline State &state(){static auto *value=new State;return *value;}
inline NativeSharedPointerLease &deleteSlot(){static auto *value=new NativeSharedPointerLease;return *value;}
inline bool installObserver(const Observer *next) {
    const Observer *empty=nullptr;
    return next && (state().observer.compare_exchange_strong(empty,next) || empty==next);
}
class SourceScope;
inline SourceScope *&scope(){static thread_local SourceScope *value=nullptr;return value;}
class SourceScope {
public:
    SourceScope(std::uint64_t ticket,std::uintptr_t device):ticket(ticket),device(device),previous(scope()) {
        if(ticket && device && !previous){scope()=this;active=true;managedMode.enter();}
    }
    ~SourceScope(){if(active)scope()=previous;}
    SourceScope(const SourceScope &)=delete;
    SourceScope &operator=(const SourceScope &)=delete;
    explicit operator bool() const{return active;}
    Emission emission() const{return outcome;}
    const char *failure() const{return reason;}
private:
    friend void enqueued(const Frame &) noexcept;
    friend void unlocking(const Frame &,Read) noexcept;
    std::uint64_t ticket=0;std::uintptr_t device=0,owner=0;
    SourceScope *previous=nullptr;bool active=false,attempted=false,notificationExited=false;MacSpeedEditorNativeModeIntent::Suppression managedMode;
    Emission outcome=Emission::None;const char *reason="";
    void fail(const char *message) noexcept {
        outcome=Emission::Failed;reason=message;
        if(const auto listener=state().observer.load(std::memory_order_acquire))
            if(listener->failed)listener->failed(ticket,message);
    }
};
inline void enqueued(const Frame &frame) noexcept {
    auto *current=scope();if(!current || frame.link-state().slide.load()!=0x1009b22d0ULL || frame.arguments[1]!=605)return;
    if(current->attempted || frame.preserved[0]!=current->device || frame.arguments[2] || frame.arguments[3] || !frame.arguments[0]) {
        current->fail("native-stop-enqueue-provenance-changed");return;
    }
    current->attempted=true;current->owner=frame.arguments[0];
}
inline void unlocking(const Frame &frame,Read read=MacNativeImageVerification::copyMemory) noexcept {
    auto *current=scope();if(!current)return;
    const auto slide=state().slide.load(std::memory_order_relaxed),link=frame.link-slide;
    if(link==0x1009b22d4ULL) {
        if(current->outcome==Emission::Failed)return;
        if(current->notificationExited || frame.preserved[0]!=current->device || frame.preserved[1]!=1) {
            current->fail("native-notification-exit-provenance-changed");return;
        }
        current->notificationExited=true;
        if(current->outcome==Emission::Queued)return;
        if(current->attempted) {
            current->fail("native-notification-exit-provenance-changed");return;
        }
#if defined(__aarch64__)
        std::uintptr_t forwarder=0;
        if(!read || !read(slide+0x11d328220ULL,&forwarder,sizeof(forwarder)) ||
           forwarder!=reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorSharedEnqueueEntry) ||
           MacSpeedEditorEvents::state().originalEnqueue.load()!=slide+0x1014869f4ULL) {
            current->fail("native-notification-forwarder-unverified");return;
        }
        // Verified setter/exit bodies reach this exact exit after either their
        // native context/manager gate or the sole605 enqueue call. The still
        // owned forwarder makes no-attempt an explicit gated NoAction receipt.
        current->outcome=Emission::NativeNoAction;
#else
        current->fail("native-notification-exit-unsupported");
#endif
        return;
    }
    if(!current->attempted || current->outcome!=Emission::None)return;
    if(frame.arguments[0]!=current->owner+0x158 || frame.preserved[0]!=current->owner)return;
    if(link==0x101486b88ULL){current->fail("native-stop-enqueue-exception");return;}
    if(link!=0x101486b58ULL)return;
    std::uintptr_t tail=0,next=0;std::uint64_t count=0,payload=0;
    // This callback runs before original unlock: no competing producer/pop can
    // move or recycle the just-appended node while these fields are copied.
    if(!read || frame.preserved[2]!=605 || frame.preserved[1]!=0 ||
       !read(current->owner+0x288,&tail,sizeof(tail)) || !tail ||
       !read(current->owner+0x298,&count,sizeof(count)) || !count ||
       !read(tail+8,&next,sizeof(next)) || next!=current->owner+0x288 ||
       !read(tail+0x10,&payload,sizeof(payload)) || payload!=605) {
        current->fail("native-stop-appended-node-unverified");return;
    }
    const auto listener=state().observer.load(std::memory_order_acquire);
    if(!listener || !listener->queued){current->fail("native-stop-node-observer-unavailable");return;}
    current->outcome=Emission::Queued;listener->queued(current->ticket,current->owner,tail);
}
inline void removing(const Frame &frame) noexcept {
    const auto link=frame.link-state().slide.load(std::memory_order_relaxed);
    Removal why;
    switch(link) {
    case 0x101486fa8ULL:why=Removal::Pop;break;
    case 0x101486b0cULL:why=Removal::Evicted;break;
    case 0x101486064ULL:case 0x101485f70ULL:case 0x101486cf4ULL:why=Removal::Destroyed;break;
    default:return;
    }
    const auto listener=state().observer.load(std::memory_order_acquire);
    if(!listener || !listener->removed)return;
    listener->removed(frame.arguments[0],frame.preserved[0],why,
        why==Removal::Pop?reinterpret_cast<int *>(frame.preserved[2]):nullptr,
        why==Removal::Pop?reinterpret_cast<int *>(frame.preserved[1]):nullptr);
}
class Lease {
public:
    struct Result {bool ok=false;const char *reason="unsupported-architecture";};
    Lease()=default;Lease(const Lease &)=delete;Lease &operator=(const Lease &)=delete;
    Result acquire() {
#if defined(__aarch64__)
        if(owned)return {true,""};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {false,image.status};
        if(!codeMatches(image.slide) || !MacSpeedEditorNativeModeIntent::Lease::codeMatches(image.slide))return {false,"native-node-code-mismatch"};
        const auto destroy=reinterpret_cast<std::uintptr_t>(dlsym(RTLD_DEFAULT,"_ZdlPv"));
        if(!destroy)return {false,"native-node-delete-unavailable"};
        static const bool pinned=[] {Dl_info info{};return dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorQueueUnlock),&info) &&
            info.dli_fname && dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;}();
        if(!pinned)return {false,"native-node-code-cannot-be-pinned"};
        if(!SpeedEditorEnqueueLease::installListener(enqueued))return {false,"native-enqueue-listener-already-owned"};
        state().slide=image.slide;state().originalDelete=destroy;
        if(!MacSpeedEditorNativeMutexLease::installQueue([](const Frame &frame) noexcept {unlocking(frame);}))
            return {false,"native-node-unlock-subscriber-conflict"};
        if(!OpenGateSpeedEditorNodeDeleteFastPass.initialize(destroy,{image.slide+0x101486fa8ULL,image.slide+0x101486b0cULL,
            image.slide+0x101486064ULL,image.slide+0x101485f70ULL,image.slide+0x101486cf4ULL}))
            return {false,"native-node-delete-caller-table-mismatch"};
        const auto first=mutex.acquire();if(!first.ok)return {false,first.reason};
        const auto second=deleteSlot().acquire(image.slide+0x11d2b69c0ULL,destroy,
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorQueueNodeDelete));
        if(!second.ok()){release();return {false,"native-node-delete-lease-failed"};}
        deleteOwned=true;owned=true;return {true,""};
#else
        return {};
#endif
    }
    bool release() {
        owned=false;
        const auto second=deleteSlot().release(deleteOwned);deleteOwned=false;
        const auto first=mutex.release();
        return first && second.ok();
    }
    bool pending() const {return owned || deleteOwned || mutex.pending() || deleteSlot().repairPending();}
    static bool codeMatches(std::uintptr_t slide) {
        const struct {std::uintptr_t address;int size;const char *hash;} ranges[]{
            {0x1014869f4ULL,416,"af7da53adffd54ee77e102e0ebaa423b18f968850ba6b7931070d4d62cefb662"},
            {0x101486f3cULL,144,"645a35143681fa33ef975fe80a042752c3708f04283193b4dc3df09d1f16f7e0"},
            {0x1001081ecULL,28,"919e999abb40dd03cd9526cfae9288659ffc5b8cf554107d0d66762f1f405587"},
            {0x101485f90ULL,288,"e653d172f62f0a777919e1433998e94b17a18967ac15b1c2053cc63609c654b0"},
            {0x101485f24ULL,108,"0837ebd2e4b790b76daa17bd9c689143c382e7acdbd770863e31f1723cb68e8e"},
            {0x101486b94ULL,396,"07955516e222df2fa8d17dd55d68e51c301da2d5fe5a547b3ff7abde9c326317"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
private:
    bool owned=false,deleteOwned=false;MacSpeedEditorNativeMutexLease::Lease mutex;
};
}
#if defined(__aarch64__)
extern "C" __attribute__((used,noinline)) inline std::uintptr_t OpenGateSpeedEditorObserveQueueNodeDelete(const Unbound::MacSpeedEditorNativeFrame::Frame *frame) noexcept {
    using namespace Unbound::MacSpeedEditorNativeNodeOwnership;
    removing(*frame);return state().originalDelete.load(std::memory_order_acquire);
}
extern "C" __attribute__((naked,used,noinline)) inline void OpenGateSpeedEditorQueueNodeDelete(void *) {
    OPENGATE_SPEED_EDITOR_NATIVE_FAST_FRAME(OpenGateSpeedEditorNodeDeleteFastPass,OpenGateSpeedEditorObserveQueueNodeDelete)
}
#endif
