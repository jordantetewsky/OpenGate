// SPDX-License-Identifier: MIT
#pragma once
#include "nativecontextdispatch.h"
#include "../../core/speededitorinputactivity.h"
#include "../../core/speededitorphysicalkeys.h"
#include "../../core/speededitormonitorport.h"
namespace Unbound::SpeedEditorNativeMonitor {
// Converts copied native input/context evidence into platform-neutral monitor
// values. No subscriptions, UI lifetime, device writes or command execution.
inline SpeedEditorMonitor::Mapping mapping(const QJsonObject &profile,const QHash<QString,QString> &labels,
                                           const MacNativeContextDispatch::Context &context) {
    SpeedEditorMonitor::Mapping result;result.profile=profile;result.labels=labels;
    result.context=context.active;result.priority=context.priority;
    if(!context.reason.isEmpty())result.reason="Active page or panel is unavailable. Showing the last known context.";
    return result;
}
inline SpeedEditorMonitor::Input input(const SpeedEditorInputActivity::Snapshot &snapshot) {
    SpeedEditorMonitor::Input result;result.observationEpoch=snapshot.observationEpoch;
    if(snapshot.capacityExceeded)result.reason="Too many devices are connected to display input activity.";
    for(std::size_t i=0;i<snapshot.deviceCount;++i) {
        const auto &device=snapshot.devices[i];if(!device.connected)continue;
        result.connected=true;result.known=result.known || device.knownInput;
        if(const auto key=SpeedEditorPhysicalKeys::find(device.activeCustomMode))
            result.activeCustomModes.append(QString::fromLatin1(key->key));
        for(std::size_t j=0;j<device.pressedCount;++j)
            if(const auto key=SpeedEditorPhysicalKeys::find(device.pressed[j]))result.held.append(QString::fromLatin1(key->key));
        for(std::size_t j=0;j<device.pulseCount;++j)if(const auto key=SpeedEditorPhysicalKeys::find(device.pulses[j].rawKey)) {
            const auto id=QString::fromLatin1(key->key);
            result.presses[id]=qMax(result.presses.value(id),quint64(device.pulses[j].sequence));
        }
        if(device.wheelSequence>result.wheelSequence){result.wheelSequence=device.wheelSequence;result.wheelDirection=device.wheelDirection;}
    }
    result.held.removeDuplicates();result.held.sort();
    result.activeCustomModes.removeDuplicates();result.activeCustomModes.sort();return result;
}
}
