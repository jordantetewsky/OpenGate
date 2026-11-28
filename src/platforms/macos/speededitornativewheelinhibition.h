// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace Unbound {
// Lock-free reader projection of physical ownership, published by the serialized
// report filter. It never owns mappings or dereferences a native device pointer.
class SpeedEditorNativeWheelInhibition {
public:
    static constexpr std::size_t capacity=256;
    bool publish(std::uint64_t generation,std::uintptr_t device,bool held) noexcept {
        if(!generation || generation>capacity || !device)return false;
        auto &slot=entries[generation-1];
        if(slot.retired.load(std::memory_order_acquire))return false;
        const auto previous=slot.device.load(std::memory_order_acquire);
        if(previous && previous!=device)return false;
        slot.device.store(device,std::memory_order_relaxed);
        slot.held.store(held,std::memory_order_release);
        slot.active.store(true,std::memory_order_release);return true;
    }
    void retire(std::uint64_t generation) noexcept {
        if(!generation || generation>capacity)return;
        auto &slot=entries[generation-1];slot.retired.store(true,std::memory_order_release);slot.active.store(false,std::memory_order_release);
        slot.held.store(false,std::memory_order_release);
    }
    bool inhibits(std::uintptr_t device) const noexcept {
        if(!device)return false;
        for(const auto &slot:entries)if(slot.active.load(std::memory_order_acquire) &&
            slot.device.load(std::memory_order_relaxed)==device && slot.held.load(std::memory_order_acquire) &&
            slot.active.load(std::memory_order_acquire))return true;
        return false;
    }
private:
    struct Slot {std::atomic<std::uintptr_t> device{0};std::atomic<bool> active{false},held{false},retired{false};};
    std::array<Slot,capacity> entries;
};
}
