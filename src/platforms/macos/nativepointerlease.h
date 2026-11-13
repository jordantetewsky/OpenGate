// SPDX-License-Identifier: MIT
#pragma once
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <cstdint>
#include <limits>
#include <mutex>

namespace Unbound {
// Leases one aligned pointer-sized DATA slot in the current task. The caller must
// keep its mapping alive and exclude concurrent unmap/protection changes. This
// does not establish image identity, callback quiescence, or replacement lifetime.
// Release explicitly and inspect the result before unloading replacement code.
class NativePointerLease {
    static_assert(__atomic_always_lock_free(sizeof(std::uintptr_t), nullptr),
                  "pointer leases require lock-free pointer-sized atomics");
public:
    enum class Status {
        Acquired, Released, NoLease, LostOwnership, UnexpectedValue,
        InvalidArgument, Busy, RegionRejected, ProtectionFailed,
        ProtectionRestoreFailed
    };
    struct Result {
        Status status;
        kern_return_t error = KERN_SUCCESS;
        bool exchanged = false;
        bool ok() const {
            return status == Status::Acquired || status == Status::Released ||
                   status == Status::NoLease;
        }
    };
    NativePointerLease() = default;
    NativePointerLease(const NativePointerLease &) = delete;
    NativePointerLease &operator=(const NativePointerLease &) = delete;
    // Intentionally no implicit restoration: failures must be handled while the
    // replacement is still loaded. The owning adapter must explicitly release.
    bool hasLease() const { return slot_ != 0; }
    bool needsProtectionRepair() const { return pendingPage_ != 0; }

    Result acquire(std::uintptr_t slot, std::uintptr_t expected,
                   std::uintptr_t replacement) {
        std::lock_guard<std::mutex> lock(mutationMutex());
        if (hasLease() || needsProtectionRepair())
            return {Status::Busy};
        if (!slot || slot % alignof(std::uintptr_t) || expected == replacement)
            return {Status::InvalidArgument};
        const auto result = exchange(slot, expected, replacement);
        if (result.exchanged) {
            slot_ = slot;
            original_ = expected;
            replacement_ = replacement;
        }
        return {result.status == Status::Released ? Status::Acquired : result.status,
                result.error, result.exchanged};
    }

    Result release() {
        std::lock_guard<std::mutex> lock(mutationMutex());
        if (!hasLease()) {
            const auto error = repairProtection();
            return {error == KERN_SUCCESS ? Status::NoLease :
                    Status::ProtectionRestoreFailed, error};
        }
        const auto result = exchange(slot_, replacement_, original_);
        if (result.exchanged || result.status == Status::UnexpectedValue) {
            slot_ = original_ = replacement_ = 0;
        }
        return {result.status == Status::UnexpectedValue ? Status::LostOwnership :
                result.status, result.error, result.exchanged};
    }

private:
    struct Region {
        mach_vm_address_t page = 0;
        mach_vm_size_t pageSize = 0;
        vm_prot_t protection = VM_PROT_NONE;
    };
    static std::mutex &mutationMutex() {
        // Serializes all leases using this helper, including distinct slots on
        // one page. It cannot coordinate unrelated writers in the host process.
        static std::mutex mutex;
        return mutex;
    }
    static bool regionFor(std::uintptr_t slot, Region &region,
                          kern_return_t &error) {
        if (!slot || slot % alignof(std::uintptr_t) ||
            slot > std::numeric_limits<std::uintptr_t>::max() - sizeof(std::uintptr_t))
            return false;
        vm_size_t pageSize = 0;
        const auto host = mach_host_self();
        error = host_page_size(host, &pageSize);
        mach_port_deallocate(mach_task_self(), host);
        if (error != KERN_SUCCESS || !pageSize || (pageSize & (pageSize - 1)))
            return false;
        const auto page = mach_vm_address_t(slot) & ~(mach_vm_address_t(pageSize) - 1);
        if (slot - page > pageSize - sizeof(std::uintptr_t))
            return false;
        mach_vm_address_t start = slot;
        mach_vm_size_t size = 0;
        vm_region_basic_info_data_64_t info{};
        mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
        mach_port_t object = MACH_PORT_NULL;
        error = mach_vm_region(mach_task_self(), &start, &size,
                               VM_REGION_BASIC_INFO_64,
                               reinterpret_cast<vm_region_info_t>(&info),
                               &count, &object);
        if (object != MACH_PORT_NULL)
            mach_port_deallocate(mach_task_self(), object);
        if (error != KERN_SUCCESS || count != VM_REGION_BASIC_INFO_COUNT_64 ||
            !size || start > page || page - start > size ||
            pageSize > size - (page - start) ||
            !(info.protection & VM_PROT_READ) ||
            (info.protection & VM_PROT_EXECUTE))
            return false;
        region = {page, pageSize, info.protection};
        return true;
    }
    kern_return_t repairProtection() {
        if (!pendingPage_)
            return KERN_SUCCESS;
        const auto error = mach_vm_protect(mach_task_self(), pendingPage_,
                                           pendingSize_, false, pendingProtection_);
        if (error == KERN_SUCCESS) {
            pendingPage_ = pendingSize_ = 0;
            pendingProtection_ = VM_PROT_NONE;
        }
        return error;
    }
    Result exchange(std::uintptr_t slot, std::uintptr_t expected,
                    std::uintptr_t replacement) {
        Region region;
        kern_return_t error = KERN_SUCCESS;
        if (!regionFor(slot, region, error))
            return {Status::RegionRejected, error};
        if (pendingPage_ && (pendingPage_ != region.page || pendingSize_ != region.pageSize))
            return {Status::RegionRejected};
        auto *pointer = reinterpret_cast<std::uintptr_t *>(slot);
        // Avoid changing protection for an already mismatched slot. The CAS
        // below still checks again after the protection transition.
        if (__atomic_load_n(pointer, __ATOMIC_ACQUIRE) != expected) {
            error = repairProtection();
            return {error == KERN_SUCCESS ? Status::UnexpectedValue :
                    Status::ProtectionRestoreFailed, error};
        }
        // Request private copy-on-write even for an already writable mapping:
        // a writable alias must not cause a mutation of shared backing storage.
        error = mach_vm_protect(mach_task_self(), region.page, region.pageSize,
                                false, VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
        if (error != KERN_SUCCESS)
            return {Status::ProtectionFailed, error};
        if (!pendingPage_) {
            pendingPage_ = region.page;
            pendingSize_ = region.pageSize;
            pendingProtection_ = region.protection;
        }
        const bool exchanged = __atomic_compare_exchange_n(pointer, &expected,
            replacement, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
        error = repairProtection();
        if (error != KERN_SUCCESS)
            return {Status::ProtectionRestoreFailed, error, exchanged};
        return {exchanged ? Status::Released : Status::UnexpectedValue,
                KERN_SUCCESS, exchanged};
    }
    std::uintptr_t slot_ = 0, original_ = 0, replacement_ = 0;
    mach_vm_address_t pendingPage_ = 0;
    mach_vm_size_t pendingSize_ = 0;
    vm_prot_t pendingProtection_ = VM_PROT_NONE;
};
} // namespace Unbound
