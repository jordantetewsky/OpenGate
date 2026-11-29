// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorphysicalkeys.h"
#include "speededitornativesource.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace Unbound {
// Owns physical press ownership and filtered report copies. The caller serializes
// access and delivers the returned events only after its native callback returns.
// No gesture timing, command dispatch, native calls or profile persistence here.
class SpeedEditorReportFilter {
public:
    enum class Role {Actions,Modifier,Mode};
    struct Mapping {
        std::uint16_t rawKey=0;
        std::uint64_t token=0;
        Role role=Role::Actions;
        bool heldWheel=false,nativeEscWheel=false;
    };
    enum class Kind {Button,Wheel};
    struct Event {
        Kind kind=Kind::Button;
        std::uint64_t deviceGeneration=0,epoch=0,token=0,pressSequence=0,wheelRevision=0;
        std::uint16_t rawKey=0;
        bool pressed=false;
        std::array<std::uint16_t,6> heldRaw{};
        std::size_t heldCount=0;
        std::array<std::uint16_t,6> heldModifiers{};
        std::size_t modifierCount=0;
        std::int32_t wheelUnits=0;
        std::uint8_t wheelFlags=0;
        SpeedEditorNativeSource nativeSource{};
    };
    struct WheelOwnership {
        std::uint64_t token=0,epoch=0;std::uint16_t rawKey=0;
        bool dispatchable=false;
    };
    struct Batch {
        std::array<unsigned char,128> bytes{};
        std::size_t length=0;
        std::array<Event,128> events{};
        std::size_t eventCount=0;
        std::uint16_t nativeModeSelected=0;
        // An unchanged batch must use the original pointer/length. This also
        // preserves oversized or malformed input when entirely in Native mode.
        bool unchanged=true,accepted=false;
    };
    bool publish(const std::vector<Mapping> &next,std::uint64_t defaultWheelToken=0) {
        ++generation;mappingCount=0;defaultWheel=0;problem="";
        for(auto &device:devices)device.mode={};
        if(next.size()>mappings.size())return fail("mapping-capacity-exceeded");
        for(std::size_t index=0;index<next.size();++index) {
            const auto &mapping=next[index];
            if(!mapping.token || !SpeedEditorPhysicalKeys::find(mapping.rawKey) ||
               (mapping.nativeEscWheel && (mapping.rawKey!=49 || mapping.role!=Role::Actions || mapping.heldWheel)) ||
               (mapping.role!=Role::Actions && mapping.role!=Role::Modifier && mapping.role!=Role::Mode))
                return fail("invalid-physical-mapping");
            for(std::size_t i=0;i<index;++i)
                if(next[i].rawKey==mapping.rawKey)return fail("duplicate-physical-mapping");
        }
        std::copy(next.begin(),next.end(),mappings.begin());mappingCount=next.size();
        defaultWheel=defaultWheelToken;
        return true;
    }
    bool connect(std::uint64_t id) {
        if(!id)return fail("invalid-device-generation");
        if(device(id))return true;
        for(auto &slot:devices)if(!slot.id) {slot={};slot.id=id;return true;}
        return fail("device-capacity-exceeded");
    }
    // Retire input crossing a focus/context boundary without editing mappings
    // or forgetting a persistent mode. Held episodes retain their old epoch:
    // their remaining reports stay hidden until physical release, but cannot
    // dispatch or act as modifiers in the new context.
    void invalidateInput() {
        ++generation;
        for(auto &device:devices) {
            ++device.wheelRevision;
            if(device.mode.mapping.token)device.mode.epoch=generation;
        }
    }
    void retire(std::uint64_t id) {if(auto *found=device(id))*found={};}
    bool current(const Event &event) const {
        const auto *found=device(event.deviceGeneration);
        return !*problem && event.epoch==generation && found &&
            (event.kind!=Kind::Wheel || event.wheelRevision==found->wheelRevision);
    }
    // Continuous native edits keep the same physical wheel lease even between
    // reports. A release, native mode selection, or modifier change ends it.
    bool currentWheel(const Event &event) const {
        const auto *found=device(event.deviceGeneration);
        if(*problem || event.epoch!=generation || !found || event.wheelRevision!=found->wheelRevision)return false;
        const auto owner=wheel(*found);
        if(!owner.mapping.token || owner.mapping.token!=event.token || owner.epoch!=event.epoch ||
           owner.mapping.rawKey!=event.rawKey || owner.sequence!=event.pressSequence)return false;
        const auto now=eventFor(*found,owner);
        if(now.modifierCount!=event.modifierCount)return false;
        for(std::size_t i=0;i<now.modifierCount;++i) {
            bool match=false;for(std::size_t j=0;j<event.modifierCount;++j)
                if(now.heldModifiers[i]==event.heldModifiers[j])match=true;
            if(!match)return false;
        }
        return true;
    }
    std::uint64_t epoch() const {return generation;}
    const char *failure() const {return problem;}
    // A delivery failure must not expose the remainder of an owned press to
    // native processing. Publication is the explicit recovery boundary.
    void pause(const char *reason) {fail(reason);}
    bool waitingForNeutral(std::uint64_t id) const {
        const auto *found=device(id);if(!found)return false;
        for(const auto &held:found->held)
            if(held.owner.mapping.token && !held.owner.epoch)return true;
        return false;
    }
    // Derived from the latched physical episode, including stale profile epochs.
    // Native wheel inhibition survives publication until the actual release.
    bool nativeEscHeld(std::uint64_t id) const {
        const auto *found=device(id);if(!found)return false;
        for(const auto &held:found->held)if(held.key==49 && held.owner.mapping.token &&
            held.owner.mapping.nativeEscWheel && held.owner.nativeSource.mayOwnNativeWheel())return true;
        return false;
    }
    bool nativeHeld(std::uint64_t id) const {
        const auto *found=device(id);if(!found)return false;
        for(const auto &held:found->held)
            if(held.key && !held.owner.mapping.token && held.owner.nativeSource.mayOwnNativeWheel())return true;
        return false;
    }
    // Unowned input has now run through the unchanged native callback. Reconcile
    // its actual pressed state; owned episodes keep their immutable prediction.
    void reconcileNativeSources(std::uint64_t id,const SpeedEditorNativeSource::Reader &readNative) {
        auto *found=device(id);if(!found || !readNative)return;
        const auto before=wheelIdentity(*found);
        for(auto &held:found->held)if(held.key && !held.owner.mapping.token) {
            auto source=observeNative(readNative,held.key,SpeedEditorNativeSource::Observation::AfterForward);
            held.owner.nativeSource=source;
        }
        if(!(before==wheelIdentity(*found)))++found->wheelRevision;
    }
    // Called only for a verified explicit native mode-selection effect. Tree
    // membership alone cannot distinguish a remapped alias or an older press.
    void nativeModeSelected(std::uint64_t id) {
        if(auto *found=device(id)){found->mode={};++found->wheelRevision;}
    }
    WheelOwnership wheelOwnership(std::uint64_t id) const {
        const auto *found=device(id);if(!found)return {};
        const auto owner=wheel(*found);
        return {owner.mapping.token,owner.epoch,owner.mapping.rawKey,
            owner.mapping.token && owner.epoch==generation && !*problem};
    }
    // Read projection only: a retained latch suspended by a held operation is
    // not the active wheel assignment. Never infer this from the last key pulse.
    std::uint16_t activeCustomMode(std::uint64_t id) const {
        const auto *found=device(id);if(!found || *problem)return 0;
        const auto owner=wheel(*found);
        return owner.mapping.role==Role::Mode && owner.mapping.token && owner.epoch==generation?
            owner.mapping.rawKey:0;
    }
    bool pending() const {
        if(defaultWheel)return true;
        for(const auto &slot:devices) {
            if(slot.mode.mapping.token)return true;
            for(const auto &key:slot.held)if(key.owner.mapping.token)return true;
        }
        return false;
    }
    Batch process(std::uint64_t id,const unsigned char *bytes,std::size_t length,
                  const SpeedEditorNativeSource::Reader &readNative={}) {
        Batch result;result.length=length;
        const bool nativeOnly=!mappingCount && !pending();
        if(length>result.bytes.size() || (length && !bytes) || !valid(bytes,length)) {
            if(!nativeOnly) {fail("malformed-input-report");result.unchanged=false;result.length=0;}
            return result;
        }
        if(length)std::memcpy(result.bytes.data(),bytes,length);
        auto *found=device(id);
        if(!found) {
            if(!nativeOnly) {fail("unregistered-device-generation");result.unchanged=false;result.length=0;}
            return result;
        }
        result.accepted=true;
        std::size_t output=0;
        for(std::size_t offset=0;offset<length;) {
            const auto size=recordSize(bytes[offset]);
            bool keep=true;
            if(bytes[offset]==4) {
                const auto before=wheelIdentity(*found);
                const auto firstEvent=result.eventCount;
                buttons(*found,bytes+offset,result,readNative);
                if(!(before==wheelIdentity(*found)))++found->wheelRevision;
                // Presses lease the resulting wheel state, not the state before
                // this report. This also invalidates a continuous edit across a
                // modifier/native-operation round trip between GUI polls.
                for(auto i=firstEvent;i<result.eventCount;++i)result.events[i].wheelRevision=found->wheelRevision;
                for(std::size_t i=0;i<6;++i) {
                    const auto key=readKey(bytes+offset+1+2*i);
                    const auto *held=findHeld(*found,key);
                    if(held && held->owner.mapping.token) {
                        result.bytes[offset+1+2*i]=0;result.bytes[offset+2+2*i]=0;
                        result.unchanged=false;
                    }
                }
            } else if(bytes[offset]==3) {
                const auto owner=wheel(*found);
                if(owner.mapping.token) {
                    keep=false;result.unchanged=false;
                    if(owner.epoch==generation && !*problem) {
                        auto event=eventFor(*found,owner);
                        event.kind=Kind::Wheel;event.wheelFlags=bytes[offset+1];
                        const auto u=std::uint32_t(bytes[offset+2]) | (std::uint32_t(bytes[offset+3])<<8) |
                            (std::uint32_t(bytes[offset+4])<<16) | (std::uint32_t(bytes[offset+5])<<24);
                        event.wheelUnits=u<=0x7fffffffU?std::int32_t(u):std::int32_t(std::int64_t(u)-0x100000000LL);
                        append(result,event);
                    }
                }
            }
            if(keep) {
                if(output!=offset)std::memmove(result.bytes.data()+output,result.bytes.data()+offset,size);
                output+=size;
            }
            offset+=size;
        }
        result.length=output;
        if(*problem)result.eventCount=0;
        return result;
    }
private:
    struct Owner {Mapping mapping;std::uint64_t epoch=0,sequence=0;SpeedEditorNativeSource nativeSource{};};
    struct Held {std::uint16_t key=0;Owner owner;};
    struct Device {
        std::uint64_t id=0,wheelRevision=0;
        bool observed=false;
        std::array<Held,6> held{};
        Owner mode;
    };
    std::array<Mapping,43> mappings{};
    std::size_t mappingCount=0;
    std::array<Device,8> devices{};
    std::uint64_t generation=0,sequence=0,defaultWheel=0;
    const char *problem="";
    bool fail(const char *reason) {problem=reason;return false;}
    static std::size_t recordSize(unsigned char tag) {return tag==4?13:tag==3?7:tag==10?5:1;}
    static bool valid(const unsigned char *bytes,std::size_t length) {
        for(std::size_t offset=0;offset<length;) {
            const auto size=recordSize(bytes[offset]);
            if(size>length-offset)return false;
            offset+=size;
        }
        return true;
    }
    static std::uint16_t readKey(const unsigned char *bytes) {
        return std::uint16_t(bytes[0]) | (std::uint16_t(bytes[1])<<8);
    }
    Device *device(std::uint64_t id) {
        if(id)for(auto &slot:devices)if(slot.id==id)return &slot;
        return nullptr;
    }
    const Device *device(std::uint64_t id) const {
        if(id)for(const auto &slot:devices)if(slot.id==id)return &slot;
        return nullptr;
    }
    const Mapping *mapping(std::uint16_t key) const {
        for(std::size_t i=0;i<mappingCount;++i)if(mappings[i].rawKey==key)return &mappings[i];
        return nullptr;
    }
    static const Held *findHeld(const Device &device,std::uint16_t key) {
        if(key)for(const auto &held:device.held)if(held.key==key)return &held;
        return nullptr;
    }
    static SpeedEditorNativeSource observeNative(const SpeedEditorNativeSource::Reader &reader,
            std::uint16_t key,SpeedEditorNativeSource::Observation observation) {
        if(!reader)return {};
        try {const auto source=reader(key,observation);return source.logicalKey?source:SpeedEditorNativeSource{};}
        catch(...) {return {};}
    }
    Event eventFor(const Device &device,const Owner &owner) const {
        Event event;event.deviceGeneration=device.id;event.epoch=owner.epoch;
        event.token=owner.mapping.token;event.rawKey=owner.mapping.rawKey;event.pressSequence=owner.sequence;
        event.wheelRevision=device.wheelRevision;
        event.nativeSource=owner.nativeSource;
        for(const auto &held:device.held)if(held.key) {
            event.heldRaw[event.heldCount++]=held.key;
            if(held.owner.epoch==generation && held.owner.mapping.token && held.owner.mapping.role==Role::Modifier)
                event.heldModifiers[event.modifierCount++]=held.key;
        }
        return event;
    }
    // Identify the effective wheel assignment, not merely a pressed key. A mode
    // key's release keeps its latch; a held action's release, modifier transition,
    // native held operation or new mode retires that assignment's queued motion.
    struct WheelIdentity {
        Owner owner;std::uint64_t modifiers=0;
        bool operator==(const WheelIdentity &other) const {
            return owner.mapping.token==other.owner.mapping.token && owner.epoch==other.owner.epoch &&
                owner.sequence==other.owner.sequence && modifiers==other.modifiers;
        }
    };
    static_assert([] {
        for(const auto &key:SpeedEditorPhysicalKeys::inventory)if(key.rawKey>=64)return false;
        return true;
    }(),"Wheel modifier identity requires physical IDs below 64");
    WheelIdentity wheelIdentity(const Device &device) const {
        WheelIdentity result{wheel(device),0};
        for(const auto &held:device.held)
            if(held.owner.mapping.token && held.owner.epoch==generation && held.owner.mapping.role==Role::Modifier)
                result.modifiers|=std::uint64_t(1)<<held.key; // Verified physical IDs are below 64.
        return result;
    }
    void append(Batch &batch,const Event &event) {
        if(batch.eventCount==batch.events.size()) {fail("input-event-capacity-exceeded");batch.eventCount=0;return;}
        batch.events[batch.eventCount++]=event;
    }
    void buttons(Device &device,const unsigned char *record,Batch &batch,const SpeedEditorNativeSource::Reader &readNative) {
        const auto before=device.held;
        device.held={};std::size_t count=0;
        // Build the entire physical held snapshot first. In particular, action
        // events see modifiers in the same report regardless of slot order.
        for(std::size_t i=0;i<6;++i) {
            const auto key=readKey(record+1+2*i);
            if(!key || findHeld(device,key))continue;
            Held held;held.key=key;bool existed=false;
            for(const auto &old:before)if(old.key==key){held=old;existed=true;}
            if(!existed && readNative) {
                held.owner.nativeSource=observeNative(readNative,key,device.observed?
                    SpeedEditorNativeSource::Observation::Down:SpeedEditorNativeSource::Observation::Initial);
            }
            device.held[count++]=held;
        }
        if(!device.observed) {
            // Registration may begin with a key already held. Hide configured
            // custom keys, without synthesizing a press, until physical release.
            if(!*problem)for(auto &held:device.held)
                if(const auto *chosen=mapping(held.key))held.owner={*chosen,0,0,held.owner.nativeSource};
            device.observed=true;return;
        }
        for(auto &held:device.held)if(held.key) {
            bool existed=false;for(const auto &old:before)if(old.key==held.key)existed=true;
            if(existed)continue;
            const auto *chosen=!*problem?mapping(held.key):nullptr;
            if(chosen) {
                held.owner={*chosen,generation,++sequence,held.owner.nativeSource};
                if(chosen->role==Role::Mode)device.mode=held.owner;
            } else if(!readNative && held.owner.nativeSource.mayOwnNativeWheel()) {
                const auto nativeKey=held.owner.nativeSource.valid?held.owner.nativeSource.logicalKey:held.key;
                if(SpeedEditorPhysicalKeys::nativeWheelMode(nativeKey)) {
                    device.mode={};batch.nativeModeSelected=nativeKey;
                }
            }
        }
        for(const auto &old:before)if(old.key && !findHeld(device,old.key) &&
            old.owner.mapping.token && old.owner.epoch==generation && !*problem) {
            auto event=eventFor(device,old.owner);event.pressed=false;append(batch,event);
        }
        for(const auto &held:device.held)if(held.owner.mapping.token && held.owner.epoch==generation && !*problem) {
            bool existed=false;for(const auto &old:before)if(old.key==held.key)existed=true;
            if(!existed) {auto event=eventFor(device,held.owner);event.pressed=true;append(batch,event);}
        }
    }
    Owner wheel(const Device &device) const {
        Owner owner;
        // An unowned native key may be running a native held-wheel operation.
        // Yield current custom modes/holds without forgetting their latch. A
        // previously owned hold still cannot become native mid-press, however.
        if(nativeHeld(device.id) || nativeEscHeld(device.id)) {
            for(const auto &held:device.held)
                if(held.owner.mapping.token && held.owner.mapping.heldWheel && held.owner.epoch!=generation &&
                    (!owner.mapping.token || held.owner.sequence>owner.sequence))owner=held.owner;
            return owner;
        }
        // A stale or quarantined owned hold still hides its wheel input until
        // release. Its epoch prevents command delivery across publication.
        for(const auto &held:device.held)if(held.owner.mapping.token && held.owner.mapping.heldWheel &&
            (!owner.mapping.token || held.owner.sequence>owner.sequence))owner=held.owner;
        if(owner.mapping.token)return owner;
        if(device.mode.mapping.token)return device.mode;
        if(device.observed && !waitingForNeutral(device.id) && defaultWheel)
            return {{0,defaultWheel,Role::Actions,false},generation,0};
        return {};
    }
};
}
