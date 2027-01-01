// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "../../core/speededitorprecision.h"

namespace Unbound {
class SpeedEditorNativeJog {
public:
    using Operation=SpeedEditorPrecision::Operation;
    int step(std::uintptr_t device,int delta,double time,Operation operation=Operation::Jog) {
        if(device!=owner || time-lastTurn>.5)motion.reset();
        owner=device;
        lastTurn=time;
        return motion.scale(operation,rates[int(operation)],delta);
    }
    void setRates(const SpeedEditorPrecision::Rates &next){rates=next;}
    void reset(){motion.reset();owner=0;lastTurn=0;}
    bool active(double time) const {return owner && time-lastTurn<=.5;}
private:
    SpeedEditorPrecision::Motion motion;
    SpeedEditorPrecision::Rates rates{GestureSpeed::Mode::Normal,GestureSpeed::Mode::Normal,
        GestureSpeed::Mode::Normal,GestureSpeed::Mode::Normal,GestureSpeed::Mode::Normal};
    std::uintptr_t owner=0;
    double lastTurn=0;
};
// The queued dial payload is in degrees. Resolve suppresses selector 557
// while a button is down. Match the ordinary Jog scale measured in the native
// input trace, retaining fractional movement across reports within a hold.
class SpeedEditorDialInput {
public:
    static constexpr int stepsPerTurn=72;
    int fallback(double degrees) {
        if(!std::isfinite(degrees) || std::abs(degrees)>360.)return 0;
        if(degrees*remainder<0)remainder=0;
        const auto total=degrees*stepsPerTurn/360.+remainder;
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
