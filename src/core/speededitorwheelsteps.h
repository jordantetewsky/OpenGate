// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturerouter.h"
#include "speededitorjogmotion.h"
#include <QHash>
#include <cmath>

namespace Unbound {
// Converts relative wheel units into bounded directional command steps using a
// copied native Jog sensitivity. Does not read a device or change native state.
class SpeedEditorWheelSteps {
public:
    using Input=SpeedEditorGestureRouter::Input;
    using Result=SpeedEditorJogMotion::Result;
    void clear() {devices.clear();}
    void discard(quintptr device) {devices.remove(device);}
    Result advance(const Input &input,const QString &context) {
        if(!std::isfinite(input.jogScale) || input.jogScale<=0)
            return {0,"native-jog-sensitivity-unavailable"};
        if(!devices.contains(input.device) && devices.size()>=8)
            return {0,"wheel-device-capacity-exceeded"};
        auto &previous=devices[input.device];
        if(previous.token!=input.token || previous.epoch!=input.epoch ||
            previous.sequence!=input.pressSequence || previous.wheelRevision!=input.wheelRevision || previous.context!=context ||
            previous.modifiers!=input.modifiers) {
            previous={input.token,input.epoch,input.pressSequence,input.wheelRevision,context,input.modifiers,0};
        }
        return SpeedEditorJogMotion::advance(input.wheelUnits,input.jogScale,previous.fraction);
    }
private:
    struct Accumulator {
        quint64 token=0,epoch=0,sequence=0,wheelRevision=0;
        QString context;
        QStringList modifiers;
        double fraction=0;
    };
    QHash<quintptr,Accumulator> devices;
};
}
