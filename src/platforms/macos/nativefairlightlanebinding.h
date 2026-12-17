// SPDX-License-Identifier: MIT
#pragma once

#include "nativefairlightcolorimage.h"

namespace Unbound::MacNativeFairlightLaneBinding {
struct Binding {
    std::uintptr_t slide;
    std::uintptr_t viewVtable;
    std::uintptr_t update;
    std::uintptr_t markDirty;
    std::uintptr_t laneFill;
    std::uintptr_t selectionFill;
    bool clipPaint;
};

struct Header {
    std::uintptr_t slide;
    std::uintptr_t trackMarker;
    std::uintptr_t compactMeter;
    std::array<std::uintptr_t, 3> controls;
    std::array<std::uintptr_t, 3> busMarkers;
};

inline std::optional<Header> resolveHeader() {
    using namespace MacNativeFairlightColorImage;
    const auto image = MacNativeFairlightColorImage::resolve();
    if (!image) return {};
    if (image->kind == ImageKind::Baseline)
        return Header{image->slide, 0x4812a0, 0x481ae8,
                      {0x4819d8, 0x481a5c, 0x481b30}, {0x48157c, 0x481480, 0x4814b0}};
    if (image->kind == ImageKind::Beta21)
        return Header{image->slide, 0x47e5a8, 0x47ede4,
                      {0x47ecd4, 0x47ed58, 0x47ee2c}, {0x47e884, 0x47e788, 0x47e7b8}};
    return {};
}

inline std::optional<Binding> resolve() {
    using namespace MacNativeFairlightColorImage;
    const auto image = MacNativeFairlightColorImage::resolve();
    if (!image) return {};
    switch (image->kind) {
    case ImageKind::Baseline:
        return Binding{image->slide, 0x1b75ed8, 0x38e4c4, 0x338d80,
                       0xc8c9ac, 0xc90300, true};
    case ImageKind::Beta21:
        return Binding{image->slide, 0x1b5dec8, 0x38baec, 0x337a10,
                       0xc80318, 0xc83c6c, false};
    case ImageKind::Studio20:
        return {};
    }
    return {};
}
} // namespace Unbound::MacNativeFairlightLaneBinding
