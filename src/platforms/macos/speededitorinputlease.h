// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "speededitornativeevents.h"
#include <dlfcn.h>

namespace Unbound {
// Owns exact-image admission and observation-only native pointer leases; borrows
// the routing adapter's observation tap when it already owns the enqueue slot.
// The owner explicitly releases; pinned callback code outlives late native calls.
class SpeedEditorInputLease {
public:
    struct Admission {
        bool ok=false;
        const char *reason="unsupported-architecture";
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;
        kern_return_t error=KERN_SUCCESS;
    };
    struct Restoration {
        const char *slot;
        bool attempted=false,restored=false,retained=false,protectionPending=false;
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;
        kern_return_t error=KERN_SUCCESS;
    };
    Admission acquire() {
#if defined(__aarch64__)
        using namespace MacSpeedEditorEvents;
        if(pending())return {false,"lease-already-pending"};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {false,image.status};
        if(!codeMatches(image.slide))return {false,"loaded-code-mismatch"};
        // Restoration is not quiescence: another thread may already hold the
        // replaced function pointer. Never unload this callback's containing code.
        static const bool pinned=[] {
            Dl_info info{};
            return dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorDialEntry),&info) && info.dli_fname &&
                dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;
        }();
        if(!pinned)return {false,"callback-code-cannot-be-pinned"};
        if(!claimCapture())return {false,"one-capture-per-resolve-launch"};
        auto &s=state();
        s.slide.store(image.slide,std::memory_order_relaxed);
        s.originalEnqueue.store(image.slide+0x1014869f4ULL,std::memory_order_release);
        s.originalDial.store(image.slide+0x1009b956cULL,std::memory_order_release);
        borrowedRouting=s.routingObserverAvailable.load(std::memory_order_acquire);
        if(!borrowedRouting) {
            const auto enqueue=enqueueLease.acquire(image.slide+0x11d328220ULL,image.slide+0x1014869f4ULL,
                reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorEnqueueEntry));
            if(!enqueue.ok())return {false,"enqueue-lease-failed",enqueue.status,enqueue.error};
        }
        const auto dial=dialLease.acquire(image.slide+0x11d2e9738ULL,image.slide+0x1009b956cULL,
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorDialEntry));
        if(!dial.ok())return {false,"dial-lease-failed",dial.status,dial.error};
        return {true,"native-observation-leases-acquired"};
#else
        return {};
#endif
    }
    // Caller handles partial acquisition failure through this same release path,
    // including a successful CAS followed by a protection-restoration failure.
    std::array<Restoration,2> release() {
        MacSpeedEditorEvents::state().armed.store(false,std::memory_order_release);
        return {restore(dialLease,"dial"),restore(enqueueLease,"enqueue")};
    }
    bool pending() const {
        return dialLease.hasLease() || enqueueLease.hasLease() ||
            dialLease.needsProtectionRepair() || enqueueLease.needsProtectionRepair();
    }
    bool borrowingRoutingObserver() const {return borrowedRouting;}
private:
    NativePointerLease enqueueLease,dialLease;
    bool borrowedRouting=false;
    static Restoration restore(NativePointerLease &lease,const char *slot) {
        if(!lease.hasLease() && !lease.needsProtectionRepair())return {slot};
        const auto result=lease.release();
        return {slot,true,result.exchanged,lease.hasLease(),lease.needsProtectionRepair(),result.status,result.error};
    }
public:
    // Shared exact-image ABI guard for observation and execution adapters.
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x1009b30e0ULL,2668,"1760575306b949d40c9843b9847bded15f5077388a2ece17dcb5a1f5c41b2931"},
            {0x1009b0d64ULL,1060,"3af8f9bfd6543d2a85f972caaa8a30dd75c41bd7d7bab33ddffb16f8246f7669"},
            {0x1009b06bcULL,1608,"d6d181dbffe3afd4ea37db27d9378877402d20f93f51876ee45ad1e4833502d8"},
            {0x1009b2240ULL,464,"ffc610ca966b4f8d602e6a4b192d787b226e771e368a2e11d5767ce85259a53a"},
            {0x1014869f4ULL,416,"af7da53adffd54ee77e102e0ebaa423b18f968850ba6b7931070d4d62cefb662"},
            {0x1009b956cULL,228,"54616afadf3adc8904aa6298dd9bc8ffe7f44f1a00e8981aa32e7301adf00b20"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),std::size_t(bytes.size())) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
} // namespace Unbound
