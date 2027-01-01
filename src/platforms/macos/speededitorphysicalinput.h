// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativerouting.h"
#include "../../core/speededitorcommandruntime.h"

namespace Unbound {
// Translate the verified hardware inventory and queue events into the shared
// profile runtime's input port. The owning adapter controls the routing lifetime.
class SpeedEditorPhysicalInput {
public:
    static void connect(SpeedEditorCommandRuntime::Port &port,SpeedEditorNativeRouting &routing) {
        for(const auto &control:speedEditorPhysicalKeys)
            port.controls.append({QString::fromLatin1(control.key),control.logicalKey,control.selector});
        // Mode selection remains native. Only the verified dial payload
        // for the selected mode enters an assigned direction.
        port.controls.append({"dial",0,0,false});
        port.controls.append({"shtl",28,0,false});
        port.controls.append({"jog",29,0,false});
        port.controls.append({"scrl",30,0,false});
        port.setRates=[&routing](const auto &rates){
            routing.setRates(rates);
            // A profile with only native buttons still needs the wheel
            // adapter when a saved rate differs from Resolve's default.
            if(std::any_of(rates.begin(),rates.end(),[](auto mode){return mode!=GestureSpeed::Mode::Normal;}))
                routing.acquire();
        };
        port.acquire=[&routing] {
            const auto result=routing.acquire();
            return result.ok?QString():QString::fromLatin1(result.reason);
        };
        port.publish=[&routing](const QList<SpeedEditorCommandRuntime::Mapping> &mappings) {
            std::vector<SpeedEditorNativeRouting::Mapping> native;
            native.reserve(std::size_t(mappings.size()));
            for(const auto &mapping:mappings) {
                SpeedEditorNativeRouting::Mapping item{mapping.logicalKey,mapping.selector,mapping.token,mapping.left,mapping.right};
                item.mode=mapping.mode;
                item.modifier=mapping.modifier;
                item.dialPartners.assign(mapping.dialPartners.begin(),mapping.dialPartners.end());
                item.chordPartners.assign(mapping.chordPartners.begin(),mapping.chordPartners.end());
                native.push_back(item);
            }
            routing.publish(std::move(native));
        };
        port.takeReady=[&routing] {
            QList<SpeedEditorCommandRuntime::Request> requests;
            for(const auto &request:routing.takeReady())
                requests.append({request.token,request.logicalKey,quintptr(request.device),request.epoch,request.value,request.time,request.steps,request.mode});
            return requests;
        };
        port.release=[&routing] {return routing.release();};
        port.inputFailure=[&routing] {return QString::fromLatin1(routing.failure());};
    }
};
}
