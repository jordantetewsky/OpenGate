// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorhidreports.h"
#include <array>

namespace Unbound {
// Bounded physical-input snapshots for independent read-only observers. The
// adapter serializes access and owns visibility; this model never dispatches.
class SpeedEditorInputActivity {
public:
    static constexpr std::size_t deviceCapacity=16,pulseCapacity=64;
    struct PressPulse {std::uint16_t rawKey=0;std::uint64_t sequence=0;};
    struct Device {
        std::uint64_t generation=0;bool connected=false,knownInput=false;
        std::array<std::uint16_t,6> pressed{};std::size_t pressedCount=0;
        std::array<PressPulse,pulseCapacity> pulses{};std::size_t pulseCount=0;
        int wheelDirection=0;std::uint64_t wheelSequence=0;unsigned wheelFlags=0;
        // Supplied by the existing routing owners when a snapshot is copied;
        // raw input observation never guesses mode activation or hardware LEDs.
        std::uint16_t activeCustomMode=0;
    };
    struct Snapshot {
        bool observing=false,capacityExceeded=false;std::uint64_t observationEpoch=0,revision=0,invalidReports=0;
        std::array<Device,deviceCapacity> devices{};std::size_t deviceCount=0;
    };
    void connect(std::uint64_t generation) {
        if(!generation || find(generation))return;
        Slot *available=nullptr;
        for(auto &slot:deviceStates)if(!slot.view.generation){available=&slot;break;}
        if(!available)for(auto &slot:deviceStates)if(!slot.view.connected && (!available || slot.view.generation<available->view.generation))available=&slot;
        if(!available){overflow=true;++revision;return;}
        *available={};available->view.generation=generation;available->view.connected=true;++revision;
    }
    void retire(std::uint64_t generation) {
        if(auto *slot=find(generation)) {
            slot->view.connected=false;slot->view.pressed={};slot->view.pressedCount=0;
            slot->view.wheelDirection=0;slot->view.pulses={};slot->view.pulseCount=0;++revision;
        }
    }
    void observe(std::uint64_t generation,const unsigned char *bytes,std::size_t length) {
        auto *slot=find(generation);if(!slot || !slot->view.connected)return;
        if(!bytes || !length || length>128){++invalidReports;++revision;return;}
        const auto reports=SpeedEditorHidReports::decode(bytes,length);
        for(const auto &report:reports)if(report.kind==SpeedEditorHidReports::Report::Kind::Unknown ||
            report.kind==SpeedEditorHidReports::Report::Kind::Truncated){++invalidReports;++revision;return;}
        auto &view=slot->view;
        for(const auto &report:reports) {
            if(report.kind==SpeedEditorHidReports::Report::Kind::Buttons) {
                const auto edges=slot->held.update(report.keys);view.knownInput=true;
                view.pressed={};view.pressedCount=report.keys.size();
                std::copy(report.keys.begin(),report.keys.end(),view.pressed.begin());
                if(!edges.baseline)for(const auto key:edges.down) {
                    if(view.pulseCount==pulseCapacity) {
                        std::move(view.pulses.begin()+1,view.pulses.end(),view.pulses.begin());--view.pulseCount;
                    }
                    view.pulses[view.pulseCount++]={key,++sequence};
                }
                ++revision;
            } else if(report.kind==SpeedEditorHidReports::Report::Kind::Dial) {
                const bool absolute=report.flags&1;
                std::int64_t delta=report.dialUnits;
                if(absolute)delta=slot->absoluteKnown?std::int64_t(report.dialUnits)-slot->absoluteValue:0;
                slot->absoluteKnown=absolute;slot->absoluteValue=report.dialUnits;
                view.wheelDirection=(delta>0)-(delta<0);view.wheelFlags=report.flags;
                view.wheelSequence=++sequence;view.knownInput=true;++revision;
            }
        }
    }
    Snapshot snapshot() const {
        Snapshot result;result.observing=true;result.capacityExceeded=overflow;
        result.revision=revision;result.invalidReports=invalidReports;
        for(const auto &slot:deviceStates)if(slot.view.generation)result.devices[result.deviceCount++]=slot.view;
        return result;
    }
private:
    struct Slot {
        Device view;SpeedEditorHidReports::PressedSet held;
        bool absoluteKnown=false;std::int32_t absoluteValue=0;
    };
    std::array<Slot,deviceCapacity> deviceStates{};
    std::uint64_t revision=0,sequence=0,invalidReports=0;bool overflow=false;
    Slot *find(std::uint64_t generation) {
        if(!generation)return nullptr;
        for(auto &slot:deviceStates)if(slot.view.generation==generation)return &slot;
        return nullptr;
    }
};
}
