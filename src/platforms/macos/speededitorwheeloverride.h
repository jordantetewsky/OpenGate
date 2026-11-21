// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativewheelmode.h"
#include <array>

namespace Unbound {
// Owns temporary hardware wheel-mode overrides for immutable HID registrations.
// All calls occur under report routing serialization on the verified HID loop.
class SpeedEditorWheelOverride {
public:
    struct Result {bool ok=true,changed=false;const char *reason="";};
    explicit SpeedEditorWheelOverride(const SpeedEditorNativeWheelMode *access=nullptr):access(access) {}
    Result reconcile(std::uint64_t generation,std::uintptr_t device,std::uintptr_t hid,bool wanted,bool nativeSelected) {
        auto *lease=find(generation);if(!lease)return {false,false,"wheel-override-capacity-exceeded"};
        if(nativeSelected){*lease={};return {};}
        if(!wanted && !lease->active)return {};
        const auto &port=access?*access:SpeedEditorNativeWheelMode::native();
        auto snapshot=port.snapshot(device,hid);
        if(!snapshot.ok())return {false,false,snapshot.reason};
        if(snapshot.pressedCount || snapshot.heldKind)return {}; // Retry after native forwarding releases its operation.
        if(wanted && !lease->active) {
            if(snapshot.mode<1 || snapshot.mode>4)return {false,false,"native-wheel-restore-mode-unknown"};
            lease->savedMode=snapshot.mode;
        }
        auto result=port.requestMode(device,hid,wanted?1:lease->savedMode);
        if(!result.ok)return {false,false,result.reason};
        if(wanted) {
            if(!lease->active || result.changed){lease->awaitRelative=result.changed;lease->absoluteReports=0;}
            lease->active=true;
        } else *lease={};
        return {true,result.changed,""};
    }
    // Absolute reports already in flight after requesting relative mode are
    // suppressed. A stream that never changes format produces an explicit fault.
    Result acceptWheel(std::uint64_t generation,unsigned char flags) {
        auto *lease=find(generation);
        if(!lease || !lease->active)return {false,false,"native-wheel-relative-mode-unavailable"};
        if(!(flags&1)){lease->awaitRelative=false;lease->absoluteReports=0;return {};}
        if(lease->awaitRelative && ++lease->absoluteReports<=16)return {true,false,"wheel-relative-transition"};
        return {false,false,"unsupported-native-absolute-wheel-mode"};
    }
    void retire(std::uint64_t generation) {if(auto *lease=find(generation))*lease={};}
private:
    struct Lease {bool active=false,awaitRelative=false;int savedMode=0;unsigned absoluteReports=0;};
    std::array<Lease,256> leases{};
    const SpeedEditorNativeWheelMode *access;
    Lease *find(std::uint64_t generation) {return generation && generation<=leases.size()?&leases[generation-1]:nullptr;}
};
}
