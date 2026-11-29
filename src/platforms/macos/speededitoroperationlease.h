// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "speededitoroperationobservation.h"
#include "speededitorconsumerlease.h"
#include <dlfcn.h>

namespace Unbound {
// Owns detector observation and shares the three native consumer DATA leases.
// Restoration is explicit; callback code and state stay pinned for late calls.
class SpeedEditorOperationLease {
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
        using namespace MacSpeedEditorOperationObservation;
        if(pending())return {false,"operation-lease-already-pending"};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {false,image.status};
        if(!codeMatches(image.slide))return {false,"operation-loaded-code-mismatch"};
        const auto activate=reinterpret_cast<std::uintptr_t>(dlsym(RTLD_DEFAULT,"_ZN11QMetaObject8activateEP7QObjectPKS_iPPv"));
        if(!activate)return {false,"native-qt-activate-unavailable"};
        static const bool pinned=[] {
            Dl_info info{};
            return dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorOperationRead),&info) && info.dli_fname &&
                dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;
        }();
        if(!pinned)return {false,"operation-callback-code-cannot-be-pinned"};
        auto &s=state();s.slide.store(image.slide,std::memory_order_relaxed);
        s.originalActivate.store(activate,std::memory_order_release);
        if(!OpenGateSpeedEditorInstallOperationObserver())return {false,"operation-observer-already-owned"};
        const auto first=activateLease.acquire(image.slide+0x11d29bb30ULL,activate,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationActivate));
        if(!first.ok())return {false,"operation-activate-lease-failed",first.status,first.error};
        const auto consumer=consumerLease.acquire();
        if(!consumer.ok)return {false,consumer.reason,consumer.status,consumer.error};
        return {true,"native-operation-observation-leases-acquired"};
#else
        return {};
#endif
    }
    std::array<Restoration,4> release() {
        MacSpeedEditorOperationObservation::disarm();
        const auto consumers=consumerLease.release();
        const auto convert=[](const SpeedEditorConsumerLease::Restoration &r) {
            return Restoration{r.slot,r.attempted,r.restored,r.retained,r.protectionPending,r.status,r.error};
        };
        return {convert(consumers[0]),convert(consumers[1]),convert(consumers[2]),restore(activateLease,"operation-detector-signal")};
    }
    bool pending() const {
        return activateLease.hasLease() || activateLease.needsProtectionRepair() || consumerLease.pending();
    }
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x102bfcda0ULL,128,"8d69aca4e8b2e084de23deffbfcec86d87430a3e12b531f46ff33839fa6baad5"},
            {0x10469a118ULL,88,"81f0ca1ed631f3db0162f0bef6775a4bacc38acb8ec17930290b9a9175e1a432"},
            {0x1058a5f94ULL,40,"08fddb56ca67ad3cd5a1c7725c79d0cbd824f29e205e1beaebd999841870504c"},
            {0x108527b18ULL,12,"554dc93b69b14167dfde75e8266418452d92ccb17f62bc42fbd28d766c55fa87"},
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),std::size_t(bytes.size())) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return SpeedEditorConsumerLease::codeMatches(slide);
    }
private:
    NativePointerLease activateLease;SpeedEditorConsumerLease consumerLease;
    static Restoration restore(NativePointerLease &lease,const char *slot) {
        if(!lease.hasLease() && !lease.needsProtectionRepair())return {slot};
        const auto result=lease.release();
        return {slot,true,result.exchanged,lease.hasLease(),lease.needsProtectionRepair(),result.status,result.error};
    }
};
}
