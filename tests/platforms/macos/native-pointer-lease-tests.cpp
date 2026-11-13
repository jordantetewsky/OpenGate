// SPDX-License-Identifier: MIT
#include "src/platforms/macos/nativepointerlease.h"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

namespace {
using Lease = Unbound::NativePointerLease;
int checks = 0;
void check(bool condition, const char *message) {
    ++checks;
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}
struct Page {
    mach_vm_address_t address = 0;
    mach_vm_size_t size = vm_page_size;
    Page() {
        check(mach_vm_allocate(mach_task_self(), &address, size, VM_FLAGS_ANYWHERE)
                  == KERN_SUCCESS, "allocate private fixture page");
    }
    ~Page() {
        if (address)
            check(mach_vm_deallocate(mach_task_self(), address, size) == KERN_SUCCESS,
                  "deallocate fixture page");
    }
    std::uintptr_t slot(unsigned index = 0) const {
        return address + index * sizeof(std::uintptr_t);
    }
    void protect(vm_prot_t value) {
        check(mach_vm_protect(mach_task_self(), address, size, false, value)
                  == KERN_SUCCESS, "set fixture protection");
    }
    vm_prot_t protection() const {
        mach_vm_address_t start = address;
        mach_vm_size_t length = 0;
        vm_region_basic_info_data_64_t info{};
        mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
        mach_port_t object = MACH_PORT_NULL;
        const auto result = mach_vm_region(mach_task_self(), &start, &length,
            VM_REGION_BASIC_INFO_64, reinterpret_cast<vm_region_info_t>(&info),
            &count, &object);
        if (object != MACH_PORT_NULL)
            mach_port_deallocate(mach_task_self(), object);
        check(result == KERN_SUCCESS && start <= address && length >= size,
              "query fixture page protection");
        return info.protection;
    }
    void put(std::uintptr_t value, unsigned index = 0) {
        __atomic_store_n(reinterpret_cast<std::uintptr_t *>(slot(index)), value,
                         __ATOMIC_RELEASE);
    }
    std::uintptr_t get(unsigned index = 0) const {
        return __atomic_load_n(reinterpret_cast<std::uintptr_t *>(slot(index)),
                               __ATOMIC_ACQUIRE);
    }
};
void readOnlyRoundTrip() {
    Page page;
    page.put(0x111);
    page.protect(VM_PROT_READ);
    Lease lease;
    check(lease.release().status == Lease::Status::NoLease, "empty release is harmless");
    const auto acquired = lease.acquire(page.slot(), 0x111, 0x222);
    check(acquired.ok() && acquired.exchanged && lease.hasLease(), "acquire read-only slot");
    check(page.get() == 0x222, "replacement installed");
    check(page.protection() == VM_PROT_READ && !lease.needsProtectionRepair(),
          "acquire restores exact read-only protection");
    check(lease.acquire(page.slot(), 0x222, 0x333).status == Lease::Status::Busy,
          "active lease cannot be overwritten");
    const auto released = lease.release();
    check(released.status == Lease::Status::Released && released.exchanged,
          "release restores owned pointer");
    check(page.get() == 0x111 && !lease.hasLease(), "original pointer restored");
    check(page.protection() == VM_PROT_READ && !lease.needsProtectionRepair(),
          "release restores exact read-only protection");
}
void rejectAndCompete() {
    Page page;
    page.put(0x111);
    page.protect(VM_PROT_READ);
    Lease lease;
    check(lease.acquire(page.slot(), 0x999, 0x222).status == Lease::Status::UnexpectedValue,
          "unexpected current pointer rejected");
    check(page.get() == 0x111 && page.protection() == VM_PROT_READ && !lease.hasLease(),
          "mismatch changes neither pointer nor protection");
    check(lease.acquire(page.slot(), 0x111, 0x222).ok(), "acquire before competitor");
    page.protect(VM_PROT_READ | VM_PROT_WRITE);
    page.put(0x333);
    page.protect(VM_PROT_READ);
    check(lease.release().status == Lease::Status::LostOwnership, "detect competing replacement");
    check(page.get() == 0x333 && page.protection() == VM_PROT_READ && !lease.hasLease(),
          "never overwrite a competitor or alter its protection");
    check(lease.release().status == Lease::Status::NoLease, "lost lease is cleared");
}
void malformedAndProtected() {
    Page page;
    page.put(0x111);
    Lease lease;
    check(lease.acquire(0, 0x111, 0x222).status == Lease::Status::InvalidArgument,
          "reject null slot");
    check(lease.acquire(page.slot() + 1, 0x111, 0x222).status == Lease::Status::InvalidArgument,
          "reject unaligned slot");
    check(lease.acquire(page.slot(), 0x111, 0x111).status == Lease::Status::InvalidArgument,
          "reject ambiguous same-value lease");
    page.protect(VM_PROT_NONE);
    check(lease.acquire(page.slot(), 0x111, 0x222).status == Lease::Status::RegionRejected,
          "reject inaccessible mapping without dereference");
    page.protect(VM_PROT_READ | VM_PROT_EXECUTE);
    check(lease.acquire(page.slot(), 0x111, 0x222).status == Lease::Status::RegionRejected,
          "reject executable page");
    check(page.protection() == (VM_PROT_READ | VM_PROT_EXECUTE),
          "executable rejection leaves protection unchanged");
    const auto stale = page.address;
    check(mach_vm_deallocate(mach_task_self(), page.address, page.size) == KERN_SUCCESS,
          "unmap fixture for stale-region test");
    page.address = 0;
    check(lease.acquire(stale, 0x111, 0x222).status == Lease::Status::RegionRejected,
          "reject unmapped slot without dereference");
}
void copyOnWriteIsolation(vm_prot_t protection) {
    Page page;
    page.put(0x111);
    mach_vm_address_t alias = 0;
    vm_prot_t current = VM_PROT_NONE, maximum = VM_PROT_NONE;
    check(mach_vm_remap(mach_task_self(), &alias, page.size, 0, VM_FLAGS_ANYWHERE,
                       mach_task_self(), page.address, false, &current, &maximum,
                       VM_INHERIT_DEFAULT) == KERN_SUCCESS, "create shared fixture alias");
    auto *aliasPointer = reinterpret_cast<std::uintptr_t *>(alias);
    page.put(0x333);
    check(__atomic_load_n(aliasPointer, __ATOMIC_ACQUIRE) == 0x333,
          "fixture alias initially shares storage");
    page.put(0x111);
    page.protect(protection);
    check(mach_vm_protect(mach_task_self(), alias, page.size, false, protection)
              == KERN_SUCCESS, "set fixture alias protection");
    Lease lease;
    check(lease.acquire(page.slot(), 0x111, 0x222).ok(), "acquire with copy-on-write");
    check(page.get() == 0x222 && __atomic_load_n(aliasPointer, __ATOMIC_ACQUIRE) == 0x111,
          "copy-on-write isolates original shared backing");
    check(lease.release().ok() && page.get() == 0x111,
          "restore copy-on-write slot");
    check(page.protection() == protection, "copy-on-write restores initial protection");
    check(mach_vm_deallocate(mach_task_self(), alias, page.size) == KERN_SUCCESS,
          "deallocate fixture alias");
}
void writableAndSharedPage() {
    Page page;
    page.put(0x111);
    Lease writable;
    check(writable.acquire(page.slot(), 0x111, 0x222).ok(), "lease writable slot");
    check(page.protection() == (VM_PROT_READ | VM_PROT_WRITE), "retain writable protection");
    check(writable.release().ok() && page.get() == 0x111, "restore writable slot");
    constexpr unsigned count = 4;
    for (unsigned i = 0; i < count; ++i)
        page.put(0x111, i);
    page.protect(VM_PROT_READ);
    // Distinct leases on the same page must serialize their protection windows.
    std::vector<std::thread> workers;
    bool passed[count]{};
    for (unsigned i = 0; i < count; ++i) {
        workers.emplace_back([&, i] {
            Lease lease;
            passed[i] = true;
            for (int iteration = 0; iteration < 100; ++iteration) {
                if (!lease.acquire(page.slot(i), 0x111, 0x222 + i).ok() ||
                    !lease.release().ok()) {
                    passed[i] = false;
                    break;
                }
            }
        });
    }
    for (auto &worker : workers)
        worker.join();
    for (unsigned i = 0; i < count; ++i)
        check(passed[i] && page.get(i) == 0x111, "concurrent same-page lease round trips");
    check(page.protection() == VM_PROT_READ, "same-page transactions restore protection");
}
} // namespace
int main() {
    readOnlyRoundTrip();
    rejectAndCompete();
    malformedAndProtected();
    copyOnWriteIsolation(VM_PROT_READ);
    copyOnWriteIsolation(VM_PROT_READ | VM_PROT_WRITE);
    writableAndSharedPage();
    std::printf("PASS: %d native pointer lease checks (private fixture memory only)\n", checks);
}
