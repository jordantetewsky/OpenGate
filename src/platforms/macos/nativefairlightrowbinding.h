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
    std::size_t ordinalSlot = 0x390;
    std::size_t channelSlot = 0x398;
    std::size_t kindSlot = 0x1c0;
    std::size_t controlsDelegate = 0xc8;
    std::size_t rowBounds = 0x100;
    std::size_t rowTrack = 0x110;
    std::size_t rowSelection = 0x128;
    qint32 flexRowKind = 9;
    qint32 flexDspKind = 25;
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
    case ImageKind::Studio2121:
        return Binding{image->slide, 0x1b7e5f8, {0x1b7e878, 0x1b7e960, 0x1b7e9e8, 0x1b7ea20},
                       0x1bf5328, 0x1bfcdd0, 0x1bf9ec0, 0xc7016c, 0xc66468,
                       0xc6674c, 0xc66508, 0xc1cac0, 0xc1cae8, 0xde1ebc, 0x398, 0x3a0};
    case ImageKind::Studio2122:
        return Binding{image->slide, 0x1b7e5f8, {0x1b7e878, 0x1b7e960, 0x1b7e9e8, 0x1b7ea20},
                       0x1bf5328, 0x1bfcdd0, 0x1bf9ec0, 0xc70538, 0xc66834,
                       0xc66b18, 0xc668d4, 0xc1ce8c, 0xc1ceb4, 0xde2288, 0x398, 0x3a0};
    case ImageKind::Studio2100:
        return Binding{image->slide, 0x1b62498, {0x1b62718, 0x1b62800, 0x1b62888, 0x1b628c0},
                       0x1bd8580, 0x1bdfff8, 0x1bdd108, 0xc60274, 0xc567b0,
                       0xc56a94, 0xc56850, 0xc0cfac, 0xc0cfd4, 0xdd1eec};
    case ImageKind::Studio2104:
        return Binding{image->slide, 0x1b62498, {0x1b62718, 0x1b62800, 0x1b62888, 0x1b628c0},
                       0x1bd8580, 0x1bdfff8, 0x1bdd108, 0xc605ac, 0xc56ae8,
                       0xc56dcc, 0xc56b88, 0xc0d2e4, 0xc0d30c, 0xdd2224};
    case ImageKind::Studio2120:
        return Binding{image->slide, 0x1b7a5f8, {0x1b7a878, 0x1b7a960, 0x1b7a9e8, 0x1b7aa20},
                       0x1bf1328, 0x1bf8db8, 0x1bf5eb8, 0xc6f330, 0xc6586c,
                       0xc65b50, 0xc6590c, 0xc1bec8, 0xc1bef0, 0xde0fd4};
    case ImageKind::Studio20:
        return Binding{image->slide, 0x1b52558, {0x1b52858, 0x1b52938, 0x1b529b8, 0x1b529f0},
                       0x1bc6600, 0x1bcdea0, 0x1bcb030, 0xc60ca0, 0xc58d20,
                       0xc58fb4, 0xc58dc0, 0xc10d84, 0xc10dac, 0xdd7414,
                       0x358, 0x360, 0x198, 0xd8, 0xf8, 0x108, 0x120, 7, image->flexDspKind};
    }
    return {};
}
} // namespace Unbound::MacNativeFairlightRowBinding
