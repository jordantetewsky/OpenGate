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
    std::size_t updateSlot = 0x1e0;
    std::size_t backgroundDirty = 0xbd0;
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
    if (image->kind == ImageKind::Studio2121 || image->kind == ImageKind::Studio2122)
        return Header{image->slide, 0x48276c, 0x482fb4,
                      {0x482ea4, 0x482f28, 0x482ffc}, {0x482a48, 0x48294c, 0x48297c}};
    if (image->kind == ImageKind::Studio2100)
        return Header{image->slide, 0x47ed98, 0x47f5e0,
                      {0x47f4d0, 0x47f554, 0x47f628}, {0x47f074, 0x47ef78, 0x47efa8}};
    if (image->kind == ImageKind::Studio20)
        return Header{image->slide, 0x47a1a0, 0x47a86c, {0x47a764, 0x47a7e8, 0x47a8b4}, {}};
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
    case ImageKind::Studio2121:
        return Binding{image->slide, 0x1b7e028, 0x38ffd0, 0x33a4e0,
                       0xc91b6c, 0xc954c0, false};
    case ImageKind::Studio2122:
        return Binding{image->slide, 0x1b7e028, 0x38ffd0, 0x33a4e0,
                       0xc91f38, 0xc9588c, false};
    case ImageKind::Studio2100:
        return Binding{image->slide, 0x1b61ec8, 0x38c2c8, 0x3381dc,
                       0xc81a50, 0xc853a4, false};
    case ImageKind::Studio20:
        return Binding{image->slide, 0x1b51f08, 0, 0, 0xc826fc, 0xc86064, false, 0x220, 0xbe0};
    }
    return {};
}
} // namespace Unbound::MacNativeFairlightLaneBinding
