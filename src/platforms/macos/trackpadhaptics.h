// SPDX-License-Identifier: MIT
#pragma once
#include <objc/runtime.h>
#include <objc/message.h>
#include <cmath>

namespace Unbound {
// AppKit's default feedback performer chooses the supported haptic device.
// One optional pulse per slow, admitted jog increment; never pulse on coast.
class TrackpadHaptics {
public:
    void pulse(int delta,double rate,double now) {
        if(std::abs(delta)!=1 || rate>18 || now-last<0.05)return;
        auto manager=objc_getClass("NSHapticFeedbackManager");if(!manager)return;
        using Get=void *(*)(void *,SEL);
        using Perform=void (*)(void *,SEL,long,unsigned long);
        auto performer=reinterpret_cast<Get>(objc_msgSend)(manager,sel_registerName("defaultPerformer"));
        if(!performer)return;
        // NSHapticFeedbackPatternAlignment, NSHapticFeedbackPerformanceTimeNow.
        reinterpret_cast<Perform>(objc_msgSend)(performer,sel_registerName("performFeedbackPattern:performanceTime:"),1L,1UL);
        last=now;
    }
private:
    double last=-1;
};
}
