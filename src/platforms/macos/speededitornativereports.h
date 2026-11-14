// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "../../core/speededitorcaptureepoch.h"
#include <IOKit/hid/IOHIDLib.h>
#include <mach/mach_time.h>
#include <pthread.h>
#include <array>
#include <atomic>
#include <algorithm>
#include <vector>

namespace Unbound::MacSpeedEditorReports {
// Allocation-free raw report recording only. Registration ownership and loaded
// image admission belong to SpeedEditorReportLease; GUI code decodes drained data.
struct Event {
    std::uint64_t ticks=0,thread=0;
    std::uintptr_t device=0;
    int result=0,reportType=0;std::uint32_t reportID=0;
    std::int64_t length=0;unsigned copied=0;
    std::array<unsigned char,128> bytes{};
};
// Multi-producer, single-consumer bounded ring. Native callbacks never wait for
// a GUI reader, allocate memory, or overwrite unread reports.
template<std::size_t N> class Ring {
    static_assert((N&(N-1))==0,"ring capacity must be a power of two");
    struct Slot {std::atomic<std::uint64_t> sequence{0};Event event;};
    std::array<Slot,N> entries;
    std::atomic<std::uint64_t> write{0};std::uint64_t read=0;
public:
    Ring() {for(std::size_t i=0;i<N;++i)entries[i].sequence.store(i,std::memory_order_relaxed);}
    bool push(const Event &event) noexcept {
        auto position=write.load(std::memory_order_relaxed);
        for(unsigned attempt=0;attempt<16;++attempt) {
            auto &slot=entries[position&(N-1)];
            const auto sequence=slot.sequence.load(std::memory_order_acquire);
            const auto difference=std::int64_t(sequence-position);
            if(difference<0)return false;
            if(difference>0) {position=write.load(std::memory_order_relaxed);continue;}
            if(!write.compare_exchange_weak(position,position+1,std::memory_order_relaxed))continue;
            slot.event=event;slot.sequence.store(position+1,std::memory_order_release);return true;
        }
        return false;
    }
    bool pop(Event &event) noexcept {
        auto &slot=entries[read&(N-1)];
        if(slot.sequence.load(std::memory_order_acquire)!=read+1)return false;
        event=slot.event;slot.sequence.store(read+N,std::memory_order_release);++read;return true;
    }
};
struct Stats {
    std::uint64_t registrations=0,callbacks=0,recorded=0,buttonDrops=0,dialDrops=0,oversize=0,copyFailures=0,writers=0;
};
struct State {
    std::atomic<std::uintptr_t> originalRegister{0},originalCallback{0},slide{0};
    SpeedEditorCaptureEpoch capture;
    std::atomic<std::uint64_t> registrations{0},callbacks{0},recorded{0},buttonDrops{0},dialDrops{0},oversize{0},copyFailures{0};
    std::uint64_t drained=0; // GUI consumer only.
    Ring<8192> buttons;Ring<32768> dial;
};
inline State &state() {static auto *value=new State;return *value;} // Lifetime of registered native callbacks.
inline bool arm() {return state().capture.arm();}
inline void disarm() {state().capture.disarm();}
inline bool prepareCapture() {
    auto &s=state();if(!s.capture.idle() || s.drained!=s.recorded.load())return false;
    s.callbacks=0;s.recorded=0;s.buttonDrops=0;s.dialDrops=0;s.oversize=0;s.copyFailures=0;s.drained=0;
    return true; // Ring positions and lifetime registration count remain intact.
}
inline Stats stats() {
    auto &s=state();const auto writers=s.capture.inFlight();
    return {s.registrations.load(),s.callbacks.load(),s.recorded.load(),s.buttonDrops.load(),s.dialDrops.load(),s.oversize.load(),s.copyFailures.load(),writers};
}
inline bool dialOnly(const Event &event) noexcept {
    if(event.length<=0 || std::uint64_t(event.length)!=event.copied)return false;
    for(unsigned offset=0;offset<event.copied;offset+=7)
        if(event.bytes[offset]!=3 || event.copied-offset<7)return false;
    return true;
}
inline void record(void *context,IOReturn result,IOHIDReportType type,std::uint32_t id,const unsigned char *bytes,CFIndex length,SpeedEditorCaptureEpoch::Token token) noexcept {
    auto &s=state();SpeedEditorCaptureEpoch::Writer writer(s.capture,token);
    if(!writer)return;
    s.callbacks.fetch_add(1,std::memory_order_relaxed);
    Event event;event.ticks=mach_absolute_time();event.thread=reinterpret_cast<std::uintptr_t>(pthread_self());
    event.device=reinterpret_cast<std::uintptr_t>(context);event.result=int(result);event.reportType=int(type);event.reportID=id;event.length=length;
    if(length>0) {
        event.copied=unsigned(std::min<CFIndex>(length,event.bytes.size()));
        if(length>CFIndex(event.bytes.size()))s.oversize.fetch_add(1,std::memory_order_relaxed);
        if(!MacNativeImageVerification::copyMemory(reinterpret_cast<std::uintptr_t>(bytes),event.bytes.data(),event.copied)) {
            event.copied=0;s.copyFailures.fetch_add(1,std::memory_order_relaxed);
        }
    }
    const bool wheel=dialOnly(event);const bool stored=wheel?s.dial.push(event):s.buttons.push(event);
    if(stored)s.recorded.fetch_add(1,std::memory_order_relaxed);
    else (wheel?s.dialDrops:s.buttonDrops).fetch_add(1,std::memory_order_relaxed);
}
inline void record(void *context,IOReturn result,IOHIDReportType type,std::uint32_t id,const unsigned char *bytes,CFIndex length) noexcept {
    record(context,result,type,id,bytes,length,state().capture.token());
}
// Exactly one GUI consumer. Limit each drain to bounded work; repeated drains
// reclaim capacity throughout the fifteen-minute capture.
inline std::vector<Event> drain(std::size_t limit=4096) {
    std::vector<Event> result;result.reserve(std::min<std::size_t>(limit,4096));
    auto &s=state();Event event;
    const auto half=(limit+1)/2;
    while(result.size()<half && s.buttons.pop(event))result.push_back(event);
    while(result.size()<limit && s.dial.pop(event))result.push_back(event);
    while(result.size()<limit && s.buttons.pop(event))result.push_back(event);
    s.drained+=result.size();
    std::stable_sort(result.begin(),result.end(),[](const auto &a,const auto &b){return a.ticks<b.ticks;});
    return result;
}
} // namespace Unbound::MacSpeedEditorReports

extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRawReport(
        void *context,IOReturn result,void *sender,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) {
    using namespace Unbound::MacSpeedEditorReports;
    record(context,result,type,id,bytes,length);
    const auto original=state().originalCallback.load(std::memory_order_acquire);
    reinterpret_cast<IOHIDReportCallback>(original)(context,result,sender,type,id,bytes,length);
}
