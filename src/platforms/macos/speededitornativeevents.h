// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "../../core/speededitorcaptureepoch.h"
#include <array>
#include <atomic>
#include <pthread.h>
#include <mach/mach_time.h>

namespace Unbound::MacSpeedEditorEvents {
// Captures bounded native call provenance and forwards unchanged. No suppression,
// command execution, profile state or installation policy belongs here.
struct Frame {
    std::uintptr_t arguments[4];
    std::uintptr_t preserved[10]; // x19 ... x28, before the observer's prologue
    std::uintptr_t frame,link;
};
static_assert(sizeof(Frame)==128,"ARM64 observer frame ABI");
enum class Origin { Other, Press, Release, Dial, HeldDial, Shuttle, Mode, DialBegin, DialEnd };
struct Event {
    std::uint64_t ticks=0,thread=0;
    std::uintptr_t device=0;
    Origin origin=Origin::Other;
    int selector=0,value=0,key=0,coalesce=0,mode=-1,held=-1,heldOwner=-1;
    std::uint64_t pressed=0;
    double movement=0;
    bool stateReadable=false;
};
struct Slot { Event event;std::atomic<bool> ready{false}; };
struct State {
    std::atomic<std::uintptr_t> originalEnqueue{0},originalDial{0},slide{0};
    SpeedEditorCaptureEpoch capture;
    std::atomic<unsigned> next{0},dialSeen{0};
    static constexpr unsigned dialCapacity=98304;
    std::array<Slot,131072> entries;
};
inline State &state() {static State *value=new State;return *value;} // In-flight tail calls may outlive the Qt probe.
inline Origin origin(std::uintptr_t link,std::uintptr_t slide) {
    // Mach slides can be negative. Both addresses use unsigned modular
    // arithmetic, so subtract before matching the exact unslid return site.
    switch(link-slide) {
    case 0x1009b399cULL:return Origin::Press;
    case 0x1009b0e48ULL:return Origin::Release;
    case 0x1009b0bd4ULL:return Origin::Dial;
    case 0x1009b0c08ULL:return Origin::HeldDial;
    case 0x1009b0c74ULL:return Origin::Shuttle;
    case 0x1009b22d0ULL:return Origin::Mode;
    default:return Origin::Other;
    }
}
inline const char *name(Origin value) {
    switch(value) {
    case Origin::Press:return "native-key-down";
    case Origin::Release:return "native-key-up";
    case Origin::Dial:return "native-dial";
    case Origin::HeldDial:return "native-held-dial";
    case Origin::Shuttle:return "native-shuttle";
    case Origin::Mode:return "native-mode-request";
    case Origin::DialBegin:return "queued-dial-begin";
    case Origin::DialEnd:return "queued-dial-end";
    default:return "other-native-caller";
    }
}
inline void record(Event event,SpeedEditorCaptureEpoch::Token token) {
    auto &s=state();
    SpeedEditorCaptureEpoch::Writer writer(s.capture,token);
    if(writer) {
        // Wheel traffic cannot consume the final 32768 event positions reserved
        // for button/mode observations. Full capture never stops the native path.
        const bool dial=event.origin==Origin::Dial || event.origin==Origin::HeldDial ||
            event.origin==Origin::Shuttle || event.origin==Origin::DialBegin || event.origin==Origin::DialEnd;
        if(dial && s.dialSeen.fetch_add(1,std::memory_order_relaxed)>=State::dialCapacity) {
            return;
        }
        const auto index=s.next.fetch_add(1,std::memory_order_relaxed);
        if(index<s.entries.size()) {
            event.ticks=mach_absolute_time();event.thread=reinterpret_cast<std::uintptr_t>(pthread_self());
            // The native caller owns this device at this exact guarded callsite.
            // Bounded copies still fail closed if the observed ABI differs.
            if(event.device && event.origin!=Origin::DialBegin)event.stateReadable=
                MacNativeImageVerification::copyMemory(event.device+0x90,&event.mode,sizeof(event.mode)) &&
                MacNativeImageVerification::copyMemory(event.device+0xa0,&event.held,sizeof(event.held)) &&
                MacNativeImageVerification::copyMemory(event.device+0xa4,&event.heldOwner,sizeof(event.heldOwner)) &&
                MacNativeImageVerification::copyMemory(event.device+0x88,&event.pressed,sizeof(event.pressed));
            s.entries[index].event=event;s.entries[index].ready.store(true,std::memory_order_release);
        }
    }
}
inline void record(Event event) {record(event,state().capture.token());}
inline std::uintptr_t observe(const Frame &frame) {
    auto &s=state();
    const auto token=s.capture.token();
    if(token) {
        Event event;event.origin=origin(frame.link,s.slide.load(std::memory_order_relaxed));
        event.selector=int(frame.arguments[1]);event.value=int(frame.arguments[2]);event.coalesce=int(frame.arguments[3]);
        if(event.origin==Origin::Press || event.origin==Origin::Release) {
            event.device=frame.preserved[event.origin==Origin::Press?0:1];event.key=int(frame.preserved[2]);
        } else if(event.origin==Origin::Dial || event.origin==Origin::HeldDial || event.origin==Origin::Shuttle)event.device=frame.preserved[2];
        else if(event.origin==Origin::Mode)event.device=frame.preserved[0];
        if(event.origin!=Origin::Other || (event.selector>=308 && event.selector<=310))record(event,token);
    }
    return s.originalEnqueue.load(std::memory_order_acquire);
}
// Called only after the previous capture has drained, with admission closed.
inline bool prepareCapture() {
    auto &s=state();if(!s.capture.idle())return false;
    for(auto &entry:s.entries)entry.ready.store(false,std::memory_order_relaxed);
    s.next.store(0);s.dialSeen.store(0);return true;
}
}

#if defined(__aarch64__)
extern "C" __attribute__((used,noinline)) inline std::uintptr_t OpenGateSpeedEditorObserveEnqueue(const Unbound::MacSpeedEditorEvents::Frame *frame) {
    return Unbound::MacSpeedEditorEvents::observe(*frame);
}
// Tail-forwarding leaves the native caller's return address and stack intact,
// including native exception unwinding. The recorder never calls user commands.
extern "C" __attribute__((naked,used,noinline)) inline void OpenGateSpeedEditorEnqueueEntry(void *,int,int,int) {
    __asm__ volatile(
        "sub sp, sp, #128\n"
        "stp x0, x1, [sp, #0]\n" "stp x2, x3, [sp, #16]\n"
        "stp x19, x20, [sp, #32]\n" "stp x21, x22, [sp, #48]\n"
        "stp x23, x24, [sp, #64]\n" "stp x25, x26, [sp, #80]\n"
        "stp x27, x28, [sp, #96]\n" "stp x29, x30, [sp, #112]\n"
        "mov x0, sp\n" "bl _OpenGateSpeedEditorObserveEnqueue\n" "mov x16, x0\n"
        "ldp x0, x1, [sp, #0]\n" "ldp x2, x3, [sp, #16]\n"
        "ldp x19, x20, [sp, #32]\n" "ldp x21, x22, [sp, #48]\n"
        "ldp x23, x24, [sp, #64]\n" "ldp x25, x26, [sp, #80]\n"
        "ldp x27, x28, [sp, #96]\n" "ldp x29, x30, [sp, #112]\n"
        "add sp, sp, #128\n" "br x16\n");
}
extern "C" inline void OpenGateSpeedEditorDialEntry(void *payload) {
    using namespace Unbound::MacSpeedEditorEvents;
    const auto token=state().capture.token();
    Event event;event.origin=Origin::DialBegin;
    const auto address=reinterpret_cast<std::uintptr_t>(payload);
    Unbound::MacNativeImageVerification::copyMemory(address+0x18,&event.device,sizeof(event.device));
    Unbound::MacNativeImageVerification::copyMemory(address+8,&event.movement,sizeof(event.movement));
    record(event,token);
    const auto original=state().originalDial.load(std::memory_order_acquire);
    reinterpret_cast<void (*)(void *)>(original)(payload);
    // Do not dereference the device after native dispatch; disconnect/reentrancy
    // may have ended its lifetime. The end marker only correlates the captured ID.
    event.origin=Origin::DialEnd;event.device=0;record(event,token);
}
#endif
