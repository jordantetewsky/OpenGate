// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "../../core/gesturespeed.h"

namespace Unbound {
class SpeedEditorNativeJog {
public:
    int step(std::uintptr_t device,int delta,double time) {
        if(device!=owner || time-lastTurn>.5)motion.reset();
        owner=device;
        lastTurn=time;
        return motion.scaleNativeJog(delta);
    }
    bool active(double time) const {return owner && time-lastTurn<=.5;}
private:
    GestureSpeed::Motion motion;
    std::uintptr_t owner=0;
    double lastTurn=0;
};
// The queued dial payload is in degrees. Resolve suppresses selector 557
// while a button is down. Match the ordinary Jog scale measured in the native
// input trace, retaining fractional movement across reports within a hold.
class SpeedEditorDialInput {
public:
    int fallback(double degrees) {
        if(!std::isfinite(degrees) || std::abs(degrees)>360.)return 0;
        if(degrees*remainder<0)remainder=0;
        const auto total=degrees/5.+remainder;
        const int steps=int(total);
        remainder=total-steps;
        return steps;
    }
    void delivered() {remainder=0;}
    struct Scope {
        std::uintptr_t device=0;
        bool delivered=false;
    };
    static Scope &scope() {
        static thread_local Scope value;
        return value;
    }
private:
    double remainder=0;
};
}
