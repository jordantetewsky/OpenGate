// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Unbound {
// The verified queued dial payload holds signed turns. Resolve suppresses
// ordinary selector 557 while a physical button is down. Use the raw turn
// only for that missing delivery and preserve sub-step motion for this hold.
class SpeedEditorDialInput {
public:
    int fallback(double turns) {
        if(!std::isfinite(turns) || std::abs(turns)>1.)return 0;
        if(turns*remainder<0)remainder=0;
        const auto total=turns*96.+remainder;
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
