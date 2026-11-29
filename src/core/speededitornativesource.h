// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <functional>

namespace Unbound {
// Immutable native dispatch decision observed for one physical press. The
// report filter stores it with that press; this value owns no input or modes.
struct SpeedEditorNativeSource {
    std::uint16_t logicalKey=0;
    bool valid=false,entered=false;
    // Unknown preserves ordinary native forwarding, but cannot authorize an
    // original semantic action. Suppressed is a verified native no-action.
    bool mayOwnNativeWheel() const {return !valid || entered;}
    enum class Observation {Down,Initial,AfterForward};
    using Reader=std::function<SpeedEditorNativeSource(std::uint16_t rawKey,Observation)>;
};
}
