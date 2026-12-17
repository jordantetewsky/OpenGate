// SPDX-License-Identifier: MIT
#pragma once

#include "nativefairlightcolorimage.h"
#include <array>

namespace Unbound::MacNativeFairlightRowBinding {
struct Binding {
    std::uintptr_t slide;
    std::uintptr_t controls;
    std::array<std::uintptr_t, 4> delegate;
    std::uintptr_t audio;
    std::uintptr_t group;
    std::uintptr_t mixer;
    std::uintptr_t audioOrdinal;
    std::uintptr_t groupOrdinal;
    std::uintptr_t groupKind;
    std::uintptr_t groupChannel;
    std::uintptr_t mixerKind;
    std::uintptr_t mixerChannel;
    std::uintptr_t channelKind;
};

inline std::optional<Binding> resolve() {
    using namespace MacNativeFairlightColorImage;
    const auto image = MacNativeFairlightColorImage::resolve();
    if (!image) return {};
    switch (image->kind) {
    case ImageKind::Baseline:
        return Binding{image->slide, 0x1b764a8, {0x1b76728, 0x1b76810, 0x1b76898, 0x1b768d0},
                       0x1becc60, 0x1bf46f0, 0x1bf17f0, 0xc6b04c, 0xc61588,
                       0xc6186c, 0xc61628, 0xc17c88, 0xc17cb0, 0xddcce8};
    case ImageKind::Beta21:
        return Binding{image->slide, 0x1b5e498, {0x1b5e718, 0x1b5e800, 0x1b5e888, 0x1b5e8c0},
                       0x1bd4550, 0x1bdc030, 0x1bd9140, 0xc5eb3c, 0xc54f00,
                       0xc551e4, 0xc54fa0, 0xc0b6fc, 0xc0b724, 0xdd07b4};
    case ImageKind::Studio20:
        return {};
    }
    return {};
}
} // namespace Unbound::MacNativeFairlightRowBinding
