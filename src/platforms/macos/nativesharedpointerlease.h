// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "nativeimageverification.h"
#include <mutex>

namespace Unbound {
// Shares one exact native DATA pointer without displacing another subscriber.
// The final owner restores it; failed protection restoration stays repairable.
class NativeSharedPointerLease {
public:
    NativePointerLease::Result acquire(std::uintptr_t slot,std::uintptr_t original,std::uintptr_t entry) {
        std::lock_guard<std::mutex> lock(mutex);
        if(users) {
            std::uintptr_t current=0;
            if(slot!=address || original!=target || entry!=replacement ||
               !MacNativeImageVerification::copyMemory(slot,&current,sizeof(current)) || current!=entry)
                return {NativePointerLease::Status::UnexpectedValue};
            ++users;return {NativePointerLease::Status::Acquired};
        }
        if(lease.hasLease() || lease.needsProtectionRepair())return {NativePointerLease::Status::Busy};
        const auto result=lease.acquire(slot,original,entry);
        if(result.ok()){address=slot;target=original;replacement=entry;users=1;}
        return result;
    }
    NativePointerLease::Result release(bool client) {
        std::lock_guard<std::mutex> lock(mutex);
        if(client && users)--users;
        if(users)return {NativePointerLease::Status::NoLease};
        return lease.release();
    }
    bool repairPending() const {std::lock_guard<std::mutex> lock(mutex);
        return !users && (lease.hasLease() || lease.needsProtectionRepair());}
private:
    mutable std::mutex mutex;NativePointerLease lease;unsigned users=0;
    std::uintptr_t address=0,target=0,replacement=0;
};
}
