// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "nativeimageverification.h"
#include "speededitornativeconsumer.h"
#include <array>
#include <dlfcn.h>
#include <mutex>

namespace Unbound {
// Shares the three verified native consumer slots across capture and original
// gesture delivery. The last client restores them; no client replaces another.
class SpeedEditorConsumerLease {
public:
    struct Admission {
        bool ok=false;const char *reason="unsupported-architecture";
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;
        kern_return_t error=KERN_SUCCESS;
    };
    struct Restoration {
        const char *slot;bool attempted=false,restored=false,retained=false,protectionPending=false;
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;
        kern_return_t error=KERN_SUCCESS;
    };
    SpeedEditorConsumerLease()=default;
    SpeedEditorConsumerLease(const SpeedEditorConsumerLease &)=delete;
    SpeedEditorConsumerLease &operator=(const SpeedEditorConsumerLease &)=delete;
    Admission acquire() {
#if defined(__aarch64__)
        if(owned)return {true,"shared-native-consumer-already-owned"};
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {false,image.status};
        if(!codeMatches(image.slide))return {false,"native-consumer-code-mismatch"};
        static const bool pinned=[] {
            Dl_info info{};return dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorOperationRead),&info) &&
                info.dli_fname && dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE)!=nullptr;
        }();
        if(!pinned)return {false,"native-consumer-code-cannot-be-pinned"};
        auto &group=shared();std::lock_guard<std::mutex> lock(group.mutex);
        const auto entries=addresses(image.slide);
        if(group.users) {
            for(std::size_t i=0;i<entries.size();++i) {
                std::uintptr_t current=0;
                if(group.slide!=image.slide || !MacNativeImageVerification::copyMemory(entries[i].slot,&current,sizeof(current)) ||
                   current!=entries[i].replacement)return {false,"native-consumer-shared-slot-changed"};
            }
            ++group.users;owned=true;return {true,"shared-native-consumer-acquired"};
        }
        if(group.pending())return {false,"native-consumer-restoration-pending"};
        auto &native=MacSpeedEditorNativeConsumer::state();
        native.slide.store(image.slide,std::memory_order_relaxed);
        native.reader.store(image.slide+0x1010cbf74ULL,std::memory_order_release);
        native.pop.store(image.slide+0x101486f3cULL,std::memory_order_release);
        native.unlock.store(image.slide+0x10014ab18ULL,std::memory_order_release);
        for(std::size_t i=0;i<entries.size();++i) {
            const auto &entry=entries[i];
            const auto result=group.leases[i].acquire(entry.slot,entry.original,entry.replacement);
            if(!result.ok()) {
                for(std::size_t j=i+1;j>0;--j)group.leases[j-1].release();
                return {false,entry.name,result.status,result.error};
            }
        }
        group.slide=image.slide;group.users=1;owned=true;
        return {true,"shared-native-consumer-acquired"};
#else
        return {};
#endif
    }
    std::array<Restoration,3> release() {
        auto &group=shared();std::lock_guard<std::mutex> lock(group.mutex);
        if(owned){owned=false;--group.users;}
        std::array<Restoration,3> result{{{"operation-queue-pop"},{"operation-consumer-unlock"},{"operation-command-reader"}}};
        if(group.users)return result;
        for(std::size_t i=0;i<result.size();++i) {
            auto &lease=group.leases[2-i];
            if(!lease.hasLease() && !lease.needsProtectionRepair())continue;
            const auto restored=lease.release();
            result[i]={result[i].slot,true,restored.exchanged,lease.hasLease(),lease.needsProtectionRepair(),restored.status,restored.error};
        }
        return result;
    }
    bool pending() const {
        auto &group=shared();std::lock_guard<std::mutex> lock(group.mutex);
        return owned || (!group.users && group.pending());
    }
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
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
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
private:
    struct Entry {std::uintptr_t slot,original,replacement;const char *name;};
    static std::array<Entry,3> addresses(std::uintptr_t slide) {
        return {{{slide+0x11d305af0ULL,slide+0x1010cbf74ULL,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationRead),"native-consumer-reader-lease-failed"},
            {slide+0x11d2bb0a0ULL,slide+0x10014ab18ULL,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationUnlock),"native-consumer-unlock-lease-failed"},
            {slide+0x11d328228ULL,slide+0x101486f3cULL,reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorOperationPop),"native-consumer-pop-lease-failed"}}};
    }
    struct Group {
        std::mutex mutex;std::array<NativePointerLease,3> leases{};
        std::uintptr_t slide=0;unsigned users=0;
        bool pending() const {for(const auto &lease:leases)if(lease.hasLease() || lease.needsProtectionRepair())return true;return false;}
    };
    bool owned=false;
    static Group &shared(){static auto *value=new Group;return *value;}
};
}
