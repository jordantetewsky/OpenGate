// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturerouter.h"
#include "speededitorreportfilter.h"

namespace Unbound {
// Read-only translation between the report filter's physical identities and the
// shared gesture/runtime input. No assignment resolution or ownership changes.
struct SpeedEditorInputTranslation {
    using Input=SpeedEditorGestureRouter::Input;
    using Event=SpeedEditorReportFilter::Event;
    static Input request(const Event &event,double jogScale) {
        Input input;
        input.token=event.token;input.logicalKey=event.rawKey;
        input.device=quintptr(event.deviceGeneration);input.epoch=event.epoch;input.pressed=event.pressed;
        input.pressSequence=event.pressSequence;input.wheel=event.kind==SpeedEditorReportFilter::Kind::Wheel;
        input.nativeSource=event.nativeSource;
        input.wheelRevision=event.wheelRevision;input.wheelUnits=event.wheelUnits;input.jogScale=jogScale;
        for(std::size_t i=0;i<event.modifierCount;++i)
            if(const auto key=SpeedEditorPhysicalKeys::find(event.heldModifiers[i]))input.modifiers.append(QString::fromLatin1(key->key));
        return input;
    }
    static Event event(const Input &input) {
        Event event;
        event.token=input.token;event.rawKey=std::uint16_t(input.logicalKey);
        event.deviceGeneration=input.device;event.epoch=input.epoch;event.pressSequence=input.pressSequence;
        event.kind=input.wheel?SpeedEditorReportFilter::Kind::Wheel:SpeedEditorReportFilter::Kind::Button;
        event.nativeSource=input.nativeSource;
        event.wheelRevision=input.wheelRevision;event.wheelUnits=input.wheelUnits;event.pressed=input.pressed;
        for(const auto &modifier:input.modifiers)for(const auto &key:SpeedEditorPhysicalKeys::inventory)
            if(modifier==QLatin1String(key.key) && event.modifierCount<event.heldModifiers.size())event.heldModifiers[event.modifierCount++]=key.rawKey;
        return event;
    }
};
}
