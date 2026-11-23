// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "speededitoroperationobservation.h"
#include <dlfcn.h>

namespace Unbound {
// Owns exact-image admission and four existing DATA-pointer observation leases.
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
        s.originalReader.store(image.slide+0x1010cbf74ULL,std::memory_order_release);
        s.originalUnlock.store(image.slide+0x10014ab18ULL,std::memory_order_release);
        s.originalPop.store(image.slide+0x101486f3cULL,std::memory_order_release);
        const auto first=activateLease.acquire(image.slide+0x11d29bb30ULL,activate,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationActivate));
        if(!first.ok())return {false,"operation-activate-lease-failed",first.status,first.error};
        const auto second=readerLease.acquire(image.slide+0x11d305af0ULL,image.slide+0x1010cbf74ULL,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationRead));
        if(!second.ok())return {false,"operation-reader-lease-failed",second.status,second.error};
        const auto third=unlockLease.acquire(image.slide+0x11d2bb0a0ULL,image.slide+0x10014ab18ULL,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationUnlock));
        if(!third.ok())return {false,"operation-unlock-lease-failed",third.status,third.error};
        const auto fourth=popLease.acquire(image.slide+0x11d328228ULL,image.slide+0x101486f3cULL,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationPop));
        if(!fourth.ok())return {false,"operation-pop-lease-failed",fourth.status,fourth.error};
        return {true,"native-operation-observation-leases-acquired"};
#else
        return {};
#endif
    }
    std::array<Restoration,4> release() {
        MacSpeedEditorOperationObservation::disarm();
        return {restore(popLease,"operation-queue-pop"),restore(unlockLease,"operation-consumer-unlock"),restore(readerLease,"operation-command-reader"),restore(activateLease,"operation-detector-signal")};
    }
    bool pending() const {
        return activateLease.hasLease() || activateLease.needsProtectionRepair() ||
            readerLease.hasLease() || readerLease.needsProtectionRepair() ||
            unlockLease.hasLease() || unlockLease.needsProtectionRepair() || popLease.hasLease() || popLease.needsProtectionRepair();
    }
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x102bfcda0ULL,128,"8d69aca4e8b2e084de23deffbfcec86d87430a3e12b531f46ff33839fa6baad5"},
            {0x10469a118ULL,88,"81f0ca1ed631f3db0162f0bef6775a4bacc38acb8ec17930290b9a9175e1a432"},
            {0x1058a5f94ULL,40,"08fddb56ca67ad3cd5a1c7725c79d0cbd824f29e205e1beaebd999841870504c"},
            {0x108527b18ULL,12,"554dc93b69b14167dfde75e8266418452d92ccb17f62bc42fbd28d766c55fa87"},
            {0x1010cbf74ULL,88,"cc11e0d32b93ba450102488b511d32b5e2e61219afbd331a91d5c7c7ca1f898d"},
            {0x101486f3cULL,144,"645a35143681fa33ef975fe80a042752c3708f04283193b4dc3df09d1f16f7e0"},
            {0x1010c52d0ULL,12,"c0ebccb6870fade5b3269c38b94c427b370e0fd9c7ceed8e2993e29fc2c7e47e"},
            {0x102d06018ULL,416,"e7d94927477ccee0d5f74aaf9f3f88a31b9e33b45affeeb59231a240b9966648"},
            {0x102d12454ULL,92,"f0ab1dfcb18abd7a31c4f57c305e9501581d2658f2fd66864f4f5edd55459d5f"},
            {0x100149da8ULL,116,"0308c3f865189856d50726a2fd958cb791284500db365f8ccb76258bce17eecc"},
            {0x10014ab18ULL,192,"cb9b66a5047f397569083cff170afcefcb09975a2bf84840c05fc7b9ec784147"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),std::size_t(bytes.size())) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
private:
    NativePointerLease activateLease,readerLease,unlockLease,popLease;
    static Restoration restore(NativePointerLease &lease,const char *slot) {
        if(!lease.hasLease() && !lease.needsProtectionRepair())return {slot};
        const auto result=lease.release();
        return {slot,true,result.exchanged,lease.hasLease(),lease.needsProtectionRepair(),result.status,result.error};
    }
};
}
