// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativewheelmode.h"
#include <array>
#include <atomic>
#include <memory>
#include <cstring>

namespace Unbound {
// Owns temporary hardware wheel-mode overrides for immutable HID registrations.
// All calls occur under report routing serialization; hardware calls additionally
// require the verified HID loop. GUI cancellation only retires provisional state.
class SpeedEditorWheelOverride {
public:
    struct Result {bool ok=true,changed=false;const char *reason="";bool nativeModeSelected=false;};
    explicit SpeedEditorWheelOverride(const SpeedEditorNativeWheelMode *access=nullptr):access(access) {}
    Result reconcile(std::uint64_t generation,std::uintptr_t device,std::uintptr_t hid,bool wanted,bool nativeSelected) {
        auto *lease=find(generation);if(!lease)return {false,false,"wheel-override-capacity-exceeded"};
        if(!lease->selectionInitialized) {
            // Baseline only the atomic receipt; no native address is read here.
            const auto initial=MacSpeedEditorNativeModeIntent::capture(device);
            if(initial.generation==generation){lease->selectionRevision=initial.selectionRevision;lease->selectionInitialized=true;}
        }
        if(nativeSelected){clear(*lease);return {};}
        if(!wanted && !lease->active && !lease->provisional &&
           !MacSpeedEditorNativeModeIntent::selectionPending(generation,device,lease->selectionRevision))return {};
        const auto &port=access?*access:SpeedEditorNativeWheelMode::native();
        auto snapshot=port.snapshot(device,hid);
        if(!snapshot.ok())return {false,false,snapshot.reason};
        if(snapshot.intent.generation==generation && snapshot.intent.selectionRevision!=lease->selectionRevision) {
            lease->selectionRevision=snapshot.intent.selectionRevision;
            lease->intentRevision=snapshot.intent.revision;
            // This is the exact native physical mode-selection call, not a
            // hardware success claim. Its actual current state remains native;
            // a later held operation may already have chosen another mode.
            clear(*lease);return {true,false,"",true};
        }
        if(snapshot.intent.generation==generation && snapshot.intent.revision!=lease->intentRevision) {
            lease->intentRevision=snapshot.intent.revision;
            if(lease->provisional)completeNativeJog(generation,lease->provisional,false);
            // Read current native state alongside its intent. Physical setters
            // share this lock; GUI callers can still be between notification
            // and write. Universal writer completion/serialization remains a
            // required source-protocol boundary (see the native-family ledger).
            if(snapshot.intent.requestedMode==snapshot.mode) {
                clear(*lease);
                if(!wanted)return {};
            }
        }
        wanted=wanted || lease->provisional!=0;
        if(snapshot.pressedCount || snapshot.heldKind)return {}; // Retry after native forwarding releases its operation.
        const bool acquiring=wanted && !lease->active;
        if(acquiring) {
            if(snapshot.mode<1 || snapshot.mode>4)return {false,false,"native-wheel-restore-mode-unknown"};
            lease->savedMode=snapshot.mode;lease->savedAlternate=snapshot.scrollAlternate;
            // A native write can succeed before its verification read fails.
            // Retain restoration authority before any possible mode mutation.
            lease->active=true;
        }
        auto result=port.requestMode(device,hid,wanted?1:lease->savedMode,wanted?false:lease->savedAlternate,&snapshot);
        if(!result.ok && std::strcmp(result.reason,"native-wheel-state-changed")==0)
            return {true,false,"native-wheel-state-changed"}; // Keep ownership and consume the new intent next time.
        if(!result.ok)return {false,false,result.reason};
        if(wanted) {
            if(acquiring || result.changed){lease->awaitRelative=result.changed;lease->absoluteReports=0;}
            lease->active=true;
        } else clear(*lease);
        return {true,result.changed,""};
    }
    Result provisionNativeJog(std::uint64_t generation,std::uint64_t token,std::uintptr_t device,std::uintptr_t hid) {
        auto *lease=find(generation);
        if(!lease || !token)return {false,false,"native-jog-provisional-token-invalid"};
        if(lease->provisional)return {false,false,"native-jog-preparation-already-pending"};
        const auto result=reconcile(generation,device,hid,true,false);
        if(!result.ok || result.nativeModeSelected)return result.nativeModeSelected?
            Result{false,false,"native-mode-selected",true}:result;
        if(!lease->active)return {false,false,"native-wheel-operation-active"};
        const auto snapshot=(access?*access:SpeedEditorNativeWheelMode::native()).snapshot(device,hid);
        if(!snapshot.ok())return {false,false,snapshot.reason};
        if(snapshot.mode!=1 || snapshot.pressedCount || snapshot.heldKind || snapshot.intent.revision!=lease->intentRevision)
            return {false,false,"native-jog-source-mode-changed"};
        lease->intent=snapshot.intent;lease->intentDevice=device;
        lease->provisional=token;lease->eligible=std::make_shared<std::atomic_bool>(true);return result;
    }
    bool completeNativeJog(std::uint64_t generation,std::uint64_t token,bool commit) {
        auto *lease=find(generation);
        if(!lease || !token || lease->provisional!=token)return false;
        if(commit && lease->intent.generation &&
           !MacSpeedEditorNativeModeIntent::matches(generation,lease->intentDevice,lease->intent.revision))return false;
        lease->provisional=0;
        // A winning Native outcome permanently selects JOG. A canceled outcome
        // leaves restoration with this same temporary lease and its saved mode.
        if(commit){lease->savedMode=1;lease->savedAlternate=false;}
        else if(lease->eligible)lease->eligible->store(false);
        lease->eligible.reset();
        return true;
    }
    std::shared_ptr<const std::atomic_bool> nativeJogEligibility(std::uint64_t generation,std::uint64_t token) {
        const auto *lease=find(generation);
        return lease && lease->provisional==token?lease->eligible:nullptr;
    }
    MacSpeedEditorNativeModeIntent::Snapshot nativeJogIntent(std::uint64_t generation,std::uint64_t token) {
        const auto *lease=find(generation);return lease && lease->provisional==token?lease->intent:MacSpeedEditorNativeModeIntent::Snapshot{};
    }
    void cancelNativePreparations() {
        for(auto &lease:leases)if(lease.provisional) {
            lease.provisional=0;if(lease.eligible)lease.eligible->store(false);lease.eligible.reset();
        }
    }
    SpeedEditorNativeWheelMode::Result requestNativeJog(std::uintptr_t device,std::uintptr_t hid,const MacSpeedEditorNativeModeIntent::Snapshot *expected=nullptr) const {
        return (access?*access:SpeedEditorNativeWheelMode::native()).requestNativeJog(device,hid,expected);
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
    void retire(std::uint64_t generation) {if(auto *lease=find(generation))clear(*lease);}
    bool active(std::uint64_t generation) const {
        return generation && generation<=leases.size() && leases[generation-1].active;
    }
    bool pending() const {for(const auto &lease:leases)if(lease.active || lease.provisional)return true;return false;}
private:
    struct Lease {
        bool active=false,awaitRelative=false,savedAlternate=false,selectionInitialized=false;
        int savedMode=0;unsigned absoluteReports=0;
        std::uint64_t provisional=0,intentRevision=0,selectionRevision=0;
        std::shared_ptr<std::atomic_bool> eligible;
        MacSpeedEditorNativeModeIntent::Snapshot intent;
        std::uintptr_t intentDevice=0;
    };
    std::array<Lease,256> leases{};
    const SpeedEditorNativeWheelMode *access;
    static void clear(Lease &lease) {
        if(lease.eligible)lease.eligible->store(false);
        const auto revision=lease.intentRevision,selection=lease.selectionRevision;
        const auto initialized=lease.selectionInitialized;
        lease={};lease.intentRevision=revision;lease.selectionRevision=selection;lease.selectionInitialized=initialized;
    }
    Lease *find(std::uint64_t generation) {return generation && generation<=leases.size()?&leases[generation-1]:nullptr;}
};
}
