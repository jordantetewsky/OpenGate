// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorruntimecommands.h"
#include "speededitorwheelsteps.h"

namespace Unbound {
// Plans ordered dial delivery using effective assignments and the existing
// fractional-step accumulator. It never dispatches or owns physical/native input.
class SpeedEditorWheelDelivery {
public:
    using Input=SpeedEditorGestureRouter::Input;
    using Context=SpeedEditorRuntimeCommands::Context;
    struct Plan {QString gesture;int repetitions=0;bool execute=true;QString reason;};
    Plan prepare(const Input &input,const QString &key,bool mode,const Context &context,
                 const SpeedEditorRuntimeCommands &commands,bool recognizedHold,
                 const std::function<bool(const QString &)> &continuous,bool doubleHeld=false) {
        const QString direction=mode?(input.wheelUnits<0?"left":"right"):
            (doubleHeld?(input.wheelUnits<0?"double_hold_left":"double_hold_right"):(input.wheelUnits<0?"hold_left":"hold_right"));
        const auto original=commands.original(key,direction,context,input.modifiers,&input.nativeSource);
        // Original held motion waits for the native detector even when Hold
        // itself has another assignment. Custom directions arbitrate separately.
        if(original.wheelRequiresHold && !recognizedHold)return {};
        const auto command=commands.resolve(key,direction,context,input.modifiers,&input.nativeSource);
        if(continuous && continuous(command.id)) {
            steps.discard(input.device);
            return {direction,1,true,{}};
        }
        if(command.id.isEmpty()) {
            steps.discard(input.device);
            return {direction,1,false,{}};
        }
        const auto motion=steps.advance(input,context.fingerprint);
        if(!motion.reason.isEmpty())return {{},0,false,motion.reason};
        // A sub-step still retires a preceding continuous function in queue
        // order, without inventing an ordinary command or rounding motion up.
        if(!motion.steps)return {direction,1,false,{}};
        return {direction,std::abs(motion.steps),true,{}};
    }
    void clear() {steps.clear();}
private:
    SpeedEditorWheelSteps steps;
};
}
