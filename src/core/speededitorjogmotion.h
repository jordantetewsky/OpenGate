// SPDX-License-Identifier: MIT
#pragma once
#include <QString>
#include <cmath>
#include <cstdint>

namespace Unbound::SpeedEditorJogMotion {
// Relative JOG's native sensitivity and fractional accumulation, shared by
// command steps and native held operations. It does not read or own a device.
struct Result { int steps=0; QString reason; };
inline Result advance(std::int32_t rawUnits,double scale,double &fraction) {
    if(!std::isfinite(scale) || scale<=0)return {0,"native-jog-sensitivity-unavailable"};
    const double total=std::fma(double(rawUnits)/4096.,scale,fraction);
    if(!std::isfinite(total) || std::abs(total)>=257.) {
        fraction=0;
        return {0,"wheel-command-capacity-exceeded"};
    }
    const double whole=std::trunc(total);
    fraction=total-whole;
    return {int(whole),{}};
}
}
