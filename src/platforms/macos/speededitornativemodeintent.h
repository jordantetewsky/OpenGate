// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativemutexlease.h"

namespace Unbound {class SpeedEditorReportRoutingTests;}
namespace Unbound::MacSpeedEditorNativeModeIntent {
// Read-only projection of real native notify=true mode requests. Existing wheel
// authority publishes immutable registrations and consumes snapshots under the
// actual device lock; this module neither selects nor restores any mode.
struct Snapshot {std::uint64_t generation=0,revision=0;int requestedMode=0;std::uint64_t selectionRevision=0;int selectedMode=0;};
struct Projection {std::atomic<std::uintptr_t> device{0};std::atomic<std::uint64_t> stamp{0},selectionStamp{0};};
inline std::array<Projection,256> &projections(){static auto *value=new std::array<Projection,256>;return *value;}
inline unsigned &suppression(){static thread_local unsigned value=0;return value;}
class Suppression {
public:
    Suppression()=default;~Suppression(){if(active)--suppression();}
    Suppression(const Suppression &)=delete;Suppression &operator=(const Suppression &)=delete;
    void enter(){if(!active){++suppression();active=true;}}
private:bool active=false;
};
inline bool publish(std::uint64_t generation,std::uintptr_t device) {
    if(!generation || generation>projections().size() || !device)return false;
    for(std::size_t i=0;i<projections().size();++i)
        if(i!=generation-1 && projections()[i].device.load(std::memory_order_acquire)==device)return false;
    auto &slot=projections()[generation-1];auto empty=std::uintptr_t{};
    return slot.device.compare_exchange_strong(empty,device) || empty==device;
}
inline void retire(std::uint64_t generation) {
    if(!generation || generation>projections().size())return;
    auto &slot=projections()[generation-1];slot.device.store(0,std::memory_order_release);slot.stamp.store(0,std::memory_order_release);slot.selectionStamp.store(0,std::memory_order_release);
}
// Capture alongside actual fields under the verified device lock. Physical
// native callers share that lock, but GUI helper1009b76a0 does not acquire it.
// A notify receipt is an intention, never proof that its subsequent write ended.
inline Snapshot capture(std::uintptr_t device) {
    if(!device)return {};
    for(std::size_t i=0;i<projections().size();++i) {
        const auto &slot=projections()[i];if(slot.device.load(std::memory_order_acquire)!=device)continue;
        const auto stamp=slot.stamp.load(std::memory_order_acquire);
        const auto selection=slot.selectionStamp.load(std::memory_order_acquire);
        return {i+1,stamp>>3,int(stamp&7),selection>>3,int(selection&7)};
    }
    return {};
}
// Atomic receipt query only; actual mode/alternate reads still require the
// device lock. No native pointer is dereferenced here.
inline bool selectionPending(std::uint64_t generation,std::uintptr_t device,std::uint64_t consumedRevision) {
    if(!generation || generation>projections().size() || !device)return false;
    const auto &slot=projections()[generation-1];
    if(slot.device.load(std::memory_order_acquire)!=device)return false;
    const auto selection=slot.selectionStamp.load(std::memory_order_acquire);
    return (selection>>3)>consumedRevision && slot.device.load(std::memory_order_acquire)==device;
}
inline bool matches(std::uint64_t generation,std::uintptr_t device,std::uint64_t revision) {
    if(!generation || generation>projections().size() || !device)return false;
    const auto &slot=projections()[generation-1];
    if(slot.device.load(std::memory_order_acquire)!=device)return false;
    const auto stamp=slot.stamp.load(std::memory_order_acquire);
    return (stamp>>3)==revision && slot.device.load(std::memory_order_acquire)==device;
}
inline void observe(const MacSpeedEditorNativeFrame::Frame &frame) noexcept {
    if(suppression() || frame.link-MacSpeedEditorNativeMutexLease::state().slide.load()!=0x1009b22d4ULL)return;
    const auto device=frame.preserved[0],mode=frame.preserved[1];if(!device || mode<1 || mode>4)return;
    std::uintptr_t caller=0;
    const bool explicitSelection=frame.frame && !(frame.frame&15) &&
        MacNativeImageVerification::copyMemory(frame.frame+8,&caller,sizeof(caller)) &&
        caller-MacSpeedEditorNativeMutexLease::state().slide.load()==0x1009b3958ULL;
    for(auto &slot:projections())if(slot.device.load(std::memory_order_acquire)==device) {
        auto old=slot.stamp.load(std::memory_order_relaxed);
        for(;;) {
            if((old>>3)==(UINT64_MAX>>3))return; // Never wrap a correspondence revision.
            const auto next=(((old>>3)+1)<<3)|mode;
            if(slot.stamp.compare_exchange_weak(old,next,std::memory_order_release,std::memory_order_relaxed)) {
                if(explicitSelection)slot.selectionStamp.store(next,std::memory_order_release);
                return;
            }
        }
    }
}
class Lease {
public:
    using Result=MacSpeedEditorNativeMutexLease::Lease::Result;
    Result acquire() {
        if(mutex.acquired())return {true,""};
#if defined(__aarch64__)
        const auto &image=MacNativeImageVerification::supportedImage();if(!image.valid)return {false,image.status};
        if(!codeMatches(image.slide))return {false,"native-mode-intent-code-mismatch"};
        (void)projections(); // Allocate the fixed projection before native callbacks can observe it.
        if(!MacSpeedEditorNativeMutexLease::installMode(observe))return {false,"native-mode-intent-subscriber-conflict"};
        return mutex.acquire();
#else
        return {};
#endif
    }
    bool release(){return mutex.release();}
    bool pending()const{return mutex.pending();}
    static bool codeMatches(std::uintptr_t slide) {
        const struct {std::uintptr_t address;int size;const char *hash;} ranges[]{
            {0x1009b3948ULL,20,"139a38c3a48056b2e78f933521526d30c30fe8e1ef0199be9ae0327d6b70c7a3"},
            {0x1009b2240ULL,464,"ffc610ca966b4f8d602e6a4b192d787b226e771e368a2e11d5767ce85259a53a"},
            {0x1012f05b0ULL,292,"652c3ff2df067abb1ed8dda10243230ee8a6e9f0c0f119ca2e69f2dc1a65bcac"},
            {0x1012f0c40ULL,20,"92acc4a99c5a8405fdba3694730435263cba59da510f51d9e6f053bebe6e5a9e"},
            {0x1012f0c54ULL,128,"99fb147959fdd195d0bcf724c30d00186497f783c75b8ebbcdcef08611db4768"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
private:
    friend class Unbound::SpeedEditorReportRoutingTests;
    MacSpeedEditorNativeMutexLease::Lease mutex;
};
}
