// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorreportlease.h"
#include "speededitorwheeloverride.h"
#include "speededitorenqueuelease.h"
#include "speededitornativewheelinhibition.h"
#include "speededitornativephysicalpolicy.h"
#include "../../core/speededitorreportfilter.h"
#include "../../core/speededitorinputactivity.h"
#include <vector>
#include <mutex>
#include <cmath>

namespace Unbound {
// Connects the shared HID callback broker to report ownership. Events become
// readable only after native forwarding returns; saved command dispatch is external.
class SpeedEditorReportRouting {
public:
    using Mapping=SpeedEditorReportFilter::Mapping;
    using Event=SpeedEditorReportFilter::Event;
    struct Ready {Event input;double jogScale=0;};
    using Admission=SpeedEditorReportLease::Admission;
    using Source=SpeedEditorReportLease::Source;
    using SourceResult=SpeedEditorReportLease::SourceResult;
    using SourceCompletion=SpeedEditorReportLease::SourceCompletion;
    using ModeResult=SpeedEditorNativeWheelMode::Result;
    // Synchronous scope only: neither borrowed source nor setter may be retained.
    // The atomic lease projection may be retained by native queue correspondence.
    using AroundSetter=std::function<ModeResult(const Source &,std::function<ModeResult()>,
        std::shared_ptr<const std::atomic_bool>,MacSpeedEditorNativeModeIntent::Snapshot)>;
    void acquireObservation() {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        if(s.observers++==0) {
            s.activity={};++s.observationEpoch;const auto connected=SpeedEditorReportLease::activeGenerations();
            for(std::size_t i=0;i<connected.count;++i)s.activity.connect(connected.values[i]);
        }
    }
    void releaseObservation() {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        if(s.observers && --s.observers==0)s.activity={};
    }
    SpeedEditorInputActivity::Snapshot activity() const {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        auto result=s.observers?s.activity.snapshot():SpeedEditorInputActivity::Snapshot{};
        for(std::size_t i=0;i<result.deviceCount;++i) {
            auto &device=result.devices[i];
            if(device.connected && s.wheel.active(device.generation))
                device.activeCustomMode=s.filter.activeCustomMode(device.generation);
        }
        result.observationEpoch=s.observationEpoch;return result;
    }
    ~SpeedEditorReportRouting() {release();}
    Admission acquire() {
        if(owned)return {true,"report-routing-owned"};
        auto &s=state();
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            if(s.owner)return {false,"report-routing-already-owned"};
            if(s.filter.pending())return {false,"previous-report-ownership-draining"};
            const auto mode=modeIntentLease().acquire();
            if(!mode.ok)return {false,mode.reason};
            const auto enqueue=wheelGateLease().acquire();
            if(!enqueue.ok){modeIntentLease().release();return {false,enqueue.reason,enqueue.status,enqueue.error};}
            if(!SpeedEditorEnqueueLease::installGate(&inhibitWheel)){wheelGateLease().release();modeIntentLease().release();return {false,"native-wheel-gate-already-owned"};}
            s.acquiring=true;
        }
        auto result=registration.acquire();if(!result.ok){finishAcquire(false);return result;}
        if(!SpeedEditorReportLease::installProcessor(&prepare,&lifecycle)) {
            registration.release();finishAcquire(false);return {false,"report-processor-already-owned"};
        }
        std::lock_guard<std::mutex> lock(s.mutex);s.acquiring=false;s.owner=true;owned=true;
        return result;
    }
    bool publish(const std::vector<Mapping> &mappings,std::uint64_t defaultWheelToken=0) {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        if(!owned && (!mappings.empty() || defaultWheelToken))return false;
        clearPending(s);s.wheel.cancelNativePreparations();return s.filter.publish(mappings,defaultWheelToken);
    }
    std::vector<Ready> takeReady() {
        if(owned && !SpeedEditorReportLease::connections())SpeedEditorReportLease::requestExistingDevices();
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        std::vector<Ready> result;result.reserve(512);
        while(result.size()<512) {
            Pending *next=nullptr;
            for(auto &slot:s.pending)if(slot.ticket && (!next || slot.ticket<next->ticket))next=&slot;
            if(!next || !next->completed || result.size()+next->count>512)break;
            for(std::size_t i=0;i<next->count;++i)if(s.filter.current(next->events[i]) &&
                SpeedEditorReportLease::activeGeneration(next->events[i].deviceGeneration))result.push_back({next->events[i],next->jogScale});
            next->clear();
        }
        return result;
    }
    void invalidateInput() {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        clearPending(s);s.wheel.cancelNativePreparations();s.filter.invalidateInput();
    }
    static SourceResult requestNativeJog(const Event &input,std::shared_ptr<const std::atomic_bool> eligible,
            bool requiresHeld,std::uint64_t ticket,AroundSetter around,SourceCompletion completed,
            std::shared_ptr<const std::atomic_bool> jobEligible={}) {
        if(jobEligible && !jobEligible->load())return {false,"native-source-job-retired"};
        return SpeedEditorReportLease::performOnGeneration(input.deviceGeneration,eligible,
            [input,eligible,requiresHeld,ticket,around=std::move(around),jobEligible](const Source &source)->SourceResult {
                auto &s=state();
                std::shared_ptr<const std::atomic_bool> leaseEligible;
                MacSpeedEditorNativeModeIntent::Snapshot intent;
                {
                    std::lock_guard<std::mutex> lock(s.mutex);
                    if((jobEligible && !jobEligible->load()) || !source.current() || !eligible->load() || !sourceCurrent(s,input,requiresHeld))
                        return {false,"native-source-input-retired"};
                    const auto prepared=s.wheel.provisionNativeJog(source.generation,ticket,
                        reinterpret_cast<std::uintptr_t>(source.context),reinterpret_cast<std::uintptr_t>(source.device));
                    if(prepared.nativeModeSelected)s.filter.nativeModeSelected(source.generation);
                    if(!prepared.ok)return {false,prepared.reason};
                    leaseEligible=s.wheel.nativeJogEligibility(source.generation,ticket);
                    intent=s.wheel.nativeJogIntent(source.generation,ticket);
                }
                unsigned calls=0;
                const auto setter=[&]()->ModeResult {
                    if(++calls!=1)return {false,false,{},"native-source-setter-already-invoked"};
                    {std::lock_guard<std::mutex> lock(s.mutex);
                        if((jobEligible && !jobEligible->load()) || !source.current() || !eligible->load() || !leaseEligible || !leaseEligible->load() || !sourceCurrent(s,input,requiresHeld))
                            return {false,false,{},"native-source-input-retired"};}
                    return s.wheel.requestNativeJog(
                        reinterpret_cast<std::uintptr_t>(source.context),reinterpret_cast<std::uintptr_t>(source.device),&intent);
                };
                ModeResult result;
                try {result=around?around(source,setter,leaseEligible,intent):setter();}
                catch(...) {result={false,false,{},"native-source-operation-exception"};}
                if(calls!=1)result={false,false,{},"native-source-setter-count-invalid"};
                if(!result.ok) {
                    std::lock_guard<std::mutex> lock(s.mutex);
                    s.wheel.completeNativeJog(source.generation,ticket,false);
                    if(source.current())reconcile(s,sourceCall(source));
                }
                return {result.ok,result.reason};
            },std::move(completed));
    }
    static SourceResult commitNativeJog(const Event &input,const std::shared_ptr<const std::atomic_bool> &eligible,
            bool requiresHeld,std::uint64_t ticket) {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        if(!eligible || !eligible->load() || !sourceCurrent(s,input,requiresHeld) ||
           !SpeedEditorReportLease::activeGeneration(input.deviceGeneration))return {false,"native-source-input-retired"};
        return s.wheel.completeNativeJog(input.deviceGeneration,ticket,true)?SourceResult{true,""}:
            SourceResult{false,"native-jog-provisional-token-retired"};
    }
    static SourceResult cancelNativeJog(std::uint64_t generation,std::uint64_t ticket,SourceCompletion completed={}) {
        auto &s=state();bool cleanup=false;
        {std::lock_guard<std::mutex> lock(s.mutex);s.wheel.completeNativeJog(generation,ticket,false);cleanup=s.wheel.active(generation);}
        if(!cleanup){if(completed)completed({true,""});return {true,""};}
        // Rollback is cleanup, so it remains eligible after the input ticket is
        // canceled. The immutable registration still gates source lifetime.
        return SpeedEditorReportLease::performCleanupOnGeneration(generation,
            [](const Source &source)->SourceResult {
                auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
                if(!source.current())return {false,"native-source-registration-retired"};
                const auto result=reconcile(s,sourceCall(source));
                if(!result.ok)return {false,result.reason};
                const auto owner=s.filter.wheelOwnership(source.generation);
                if(s.wheel.active(source.generation) && !(owner.token && owner.dispatchable))
                    return {false,"native-wheel-restoration-deferred"};
                return {true,""};
            },std::move(completed));
    }
    bool current(const Ready &ready) const {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        return s.filter.current(ready.input) && SpeedEditorReportLease::activeGeneration(ready.input.deviceGeneration);
    }
    bool currentWheel(const Event &input) const {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        return s.filter.currentWheel(input) && SpeedEditorReportLease::activeGeneration(input.deviceGeneration);
    }
    bool release() {
        auto &s=state();bool drained=false,enqueueRestored=true;
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            if(owned) {s.wheel.cancelNativePreparations();s.filter.publish({});clearPending(s);s.owner=false;owned=false;}
            drained=!s.filter.pending();
            if(drained && !s.owner && !s.acquiring)enqueueRestored=wheelGateLease().release().ok();
            releaseModeIntentIfDrained(s);
        }
        // Existing registered callbacks retain the static filter and continue
        // hiding old owned edges even if this coordinator has already gone away.
        const auto restored=registration.release();
        // Physical episodes outlive profile/coordinator release. Keep the shared
        // enqueue client until their real releases or device retirement drain them.
        return drained && restored.ok() && enqueueRestored;
    }
    bool pending() const {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);return registration.pending() || s.filter.pending() || s.wheel.pending() || wheelGateLease().pending() || modeIntentLease().pending();
    }
    const char *failure() const {
        const auto *brokerFailure=SpeedEditorReportLease::failure();if(*brokerFailure)return brokerFailure;
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);return s.filter.failure();
    }
    const char *status() const {
        if(*failure())return failure();
        {
            auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
            for(std::uint64_t generation=1;generation<=256;++generation)
                if(s.filter.waitingForNeutral(generation))return "waiting-for-neutral-speed-editor-input";
        }
        return SpeedEditorReportLease::connections()?"native-report-callback-ready":"waiting-for-native-speed-editor-registration";
    }
private:
    friend class SpeedEditorReportRoutingTests;
    struct Pending {
        std::uint64_t ticket=0;bool completed=false;std::size_t count=0;double jogScale=0;
        std::array<Event,128> events{};
        // Payload is valid only through ticket/count and overwritten before reuse.
        // Avoid a whole-queue aggregate temporary on Resolve's HID thread stack.
        void clear() noexcept {ticket=0;completed=false;count=0;jogScale=0;}
    };
    struct State {
        std::mutex mutex;SpeedEditorReportFilter filter;SpeedEditorWheelOverride wheel;bool owner=false,acquiring=false;
        SpeedEditorInputActivity activity;std::size_t observers=0;std::uint64_t observationEpoch=0;
        std::uint64_t sequence=0;std::array<Pending,64> pending;
    };
    static State &state() {static auto *value=new State;return *value;}
    static MacSpeedEditorNativeModeIntent::Lease &modeIntentLease(){static auto *value=new MacSpeedEditorNativeModeIntent::Lease;return *value;}
    static void releaseModeIntentIfDrained(const State &s) {
        if(!s.owner && !s.acquiring && !s.filter.pending() && !s.wheel.pending())modeIntentLease().release();
    }
    static SpeedEditorEnqueueLease &wheelGateLease(){static auto *value=new SpeedEditorEnqueueLease;return *value;}
    static SpeedEditorNativeWheelInhibition &wheelInhibition(){static auto *value=new SpeedEditorNativeWheelInhibition;return *value;}
    static bool inhibitWheel(std::uintptr_t device){return wheelInhibition().inhibits(device);}
    static void finishAcquire(bool ok) {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);s.acquiring=false;
        if(!ok && !s.filter.pending())wheelGateLease().release();
        releaseModeIntentIfDrained(s);
    }
    static void clearPending(State &s) noexcept {for(auto &slot:s.pending)slot.clear();}
    SpeedEditorReportLease registration;
    bool owned=false;
    static bool sourceCurrent(const State &s,const Event &input,bool requiresHeld) {
        return requiresHeld?s.filter.currentWheel(input):s.filter.current(input);
    }
    static SpeedEditorReportLease::Call sourceCall(const Source &source) {
        SpeedEditorReportLease::Call call;call.generation=source.generation;call.context=source.context;call.device=source.device;return call;
    }
    static void lifecycle(std::uint64_t generation,bool connected) noexcept {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        if(connected)s.filter.connect(generation);else {s.filter.retire(generation);s.wheel.retire(generation);wheelInhibition().retire(generation);}
        if(s.observers){if(connected)s.activity.connect(generation);else s.activity.retire(generation);}
        if(!s.owner && !s.acquiring && !s.filter.pending())wheelGateLease().release();
        releaseModeIntentIfDrained(s);
    }
    static SpeedEditorNativeSource::Reader nativeSourceReader(const SpeedEditorReportLease::Call &call) {
        return [device=reinterpret_cast<std::uintptr_t>(call.context),hid=reinterpret_cast<std::uintptr_t>(call.device)]
                (std::uint16_t raw,SpeedEditorNativeSource::Observation observation) {
            return SpeedEditorNativePhysicalPolicy::native().observe(device,hid,raw,observation);
        };
    }
    static SpeedEditorReportLease::Prepared prepare(const SpeedEditorReportLease::Call &call) noexcept {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        std::array<unsigned char,128> input{};
        const unsigned char *readable=nullptr;
        if(call.length>0 && std::uint64_t(call.length)<=input.size() &&
           MacNativeImageVerification::copyMemory(reinterpret_cast<std::uintptr_t>(call.bytes),input.data(),std::size_t(call.length)))readable=input.data();
        if(s.observers)s.activity.observe(call.generation,readable,std::size_t(call.length));
        // Resolve's verified callback ignores result/type/id and always parses
        // bytes/length. Preserve those arguments but do not bypass ownership on errors.
        auto batch=s.filter.process(call.generation,readable,std::size_t(call.length),nativeSourceReader(call));
        if(!wheelInhibition().publish(call.generation,reinterpret_cast<std::uintptr_t>(call.context),s.filter.nativeEscHeld(call.generation)))
            s.filter.pause("native-wheel-inhibition-projection-failed");
        SpeedEditorReportLease::Prepared result;result.after=&after;
        reconcile(s,call,batch.nativeModeSelected!=0);
        if(*s.filter.failure())batch.eventCount=0;
        result.replace=!batch.unchanged;result.length=CFIndex(batch.length);result.bytes=batch.bytes;
        double jogScale=0;
        for(std::size_t i=0;i<batch.eventCount;++i)if(batch.events[i].kind==SpeedEditorReportFilter::Kind::Wheel) {
            const auto mode=s.wheel.acceptWheel(call.generation,batch.events[i].wheelFlags);
            if(!mode.ok) {s.filter.pause(mode.reason);batch.eventCount=0;break;}
            if(*mode.reason) {
                for(std::size_t j=i+1;j<batch.eventCount;++j)batch.events[j-1]=batch.events[j];
                --batch.eventCount;--i;continue;
            }
            if(!MacNativeImageVerification::copyMemory(reinterpret_cast<std::uintptr_t>(call.context)+0xa8,&jogScale,sizeof(jogScale)) ||
               !std::isfinite(jogScale) || jogScale<=0) {s.filter.pause("native-jog-scale-unavailable");batch.eventCount=0;break;}
        }
        if(batch.eventCount) {
            Pending *free=nullptr;for(auto &slot:s.pending)if(!slot.ticket){free=&slot;break;}
            if(!free) {
                s.filter.pause("report-delivery-capacity-exceeded");clearPending(s);
            } else {
                free->ticket=++s.sequence;free->count=batch.eventCount;free->events=batch.events;free->jogScale=jogScale;
                result.ticket=free->ticket;result.complete=&complete;
            }
        }
        return result;
    }
    static SpeedEditorWheelOverride::Result reconcile(State &s,const SpeedEditorReportLease::Call &call,bool nativeSelected=false) noexcept {
        const auto owner=s.filter.wheelOwnership(call.generation);
        const auto result=s.wheel.reconcile(call.generation,reinterpret_cast<std::uintptr_t>(call.context),
            reinterpret_cast<std::uintptr_t>(call.device),owner.token && owner.dispatchable,nativeSelected);
        if(result.nativeModeSelected)s.filter.nativeModeSelected(call.generation);
        if(!result.ok){s.filter.pause(result.reason);clearPending(s);}
        releaseModeIntentIfDrained(s);
        return result;
    }
    static void after(const SpeedEditorReportLease::Call &call) noexcept {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        s.filter.reconcileNativeSources(call.generation,nativeSourceReader(call));reconcile(s,call);
        if(!s.owner && !s.acquiring && !s.filter.pending())wheelGateLease().release();
        releaseModeIntentIfDrained(s);
    }
    static void complete(std::uint64_t ticket,bool delivered) noexcept {
        auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);
        if(!delivered) {s.filter.pause("native-report-callback-failed");clearPending(s);return;}
        for(auto &slot:s.pending)if(slot.ticket==ticket){slot.completed=true;return;}
    }
};
}
