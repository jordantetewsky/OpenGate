// SPDX-License-Identifier: MIT
#pragma once

#include "nativefairlightcolorimage.h"
#include "nativecolordocumenttypes.h"

namespace Unbound::MacNativeFairlightLaneBinding {
struct Binding {
    std::uintptr_t slide;
    std::uintptr_t viewVtable;
    std::uintptr_t update;
    std::uintptr_t markDirty;
    std::uintptr_t laneFill;
    std::uintptr_t selectionFill;
    struct ClipDraw {
        std::uintptr_t entry, slot, fill, interfaceLink, interface, table, selection;
        std::uintptr_t tableStart, tableEnd, textEnd;
    };
    std::optional<ClipDraw> clipPaint;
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
    if (image->kind == ImageKind::Studio2104)
        return Header{image->slide, 0x47eebc, 0x47f704,
                      {0x47f5f4, 0x47f678, 0x47f74c}, {0x47f198, 0x47f09c, 0x47f0cc}};
    if (image->kind == ImageKind::Studio2120)
        return Header{image->slide, 0x482560, 0x482da8,
                      {0x482c98, 0x482d1c, 0x482df0}, {0x48283c, 0x482740, 0x482770}};
    if (image->kind == ImageKind::Studio20)
        return Header{image->slide, 0x47a1a0, 0x47a86c, {0x47a764, 0x47a7e8, 0x47a8b4}, {}};
    return {};
}

inline std::optional<Binding> resolve() {
    using namespace MacNativeFairlightColorImage;
    const auto image = MacNativeFairlightColorImage::resolve();
    if (!image) return {};
    static const auto document = MacNativeColorDocumentTypes::resolve();
    using Layout = MacNativeColorDocumentTypes::Layout;
    const auto clip = [&](Layout layout, Binding::ClipDraw draw) -> std::optional<Binding::ClipDraw> {
        if (!document || document->layout != layout) return {};
        return draw;
    };
    switch (image->kind) {
    case ImageKind::Baseline:
        return Binding{image->slide, 0x1b75ed8, 0x38e4c4, 0x338d80,
                       0xc8c9ac, 0xc90300, clip(Layout::Baseline,
                       {0xb12c30, 0x1befef0, 0xc8f7b8, 0x11df75ab0, 0x1e4dac0, 0x1b87bd8, 0x2a94b8,
                        0x1b5de70, 0x1c986e8, 0x105d208})};
    case ImageKind::Beta21:
        return Binding{image->slide, 0x1b5dec8, 0x38baec, 0x337a10,
                       0xc80318, 0xc83c6c, clip(Layout::Beta21,
                       {0xb06e98, 0x1bd7848, 0xc83124, 0x11c0383b0, 0x1e352c0, 0x1b6fba8, 0x2a8568,
                        0x1b45e60, 0x1c7fde8, 0x104a7d0})};
    case ImageKind::Studio2121:
        return Binding{image->slide, 0x1b7e028, 0x38ffd0, 0x33a4e0,
                       0xc91b6c, 0xc954c0, clip(Layout::Studio2121,
                       {0xb17884, 0x1bf85c0, 0xc94978, 0x11e061670, 0x1e5f2c0, 0x1b90230, 0x2aaa24,
                        0x1b65e70, 0x1ca0de0, 0x10621e0})};
    case ImageKind::Studio2122:
        return Binding{image->slide, 0x1b7e028, 0x38ffd0, 0x33a4e0,
                       0xc91f38, 0xc9588c, clip(Layout::Studio2122,
                       {0xb17c50, 0x1bf85c0, 0xc94d44, 0x11e0970b0, 0x1e5f2c0, 0x1b90230, 0x2aaa24,
                        0x1b65e70, 0x1ca0de0, 0x10625ac})};
    case ImageKind::Studio2100:
        return Binding{image->slide, 0x1b61ec8, 0x38c2c8, 0x3381dc,
                       0xc81a50, 0xc853a4, clip(Layout::Studio2100,
                       {0xb09334, 0x1bdb810, 0xc8485c, 0x11c1b1d50, 0x1e392c0, 0x1b73bc8, 0x2a8b04,
                        0x1b49e60, 0x1c83da0, 0x104bf38})};
    case ImageKind::Studio2104:
        return Binding{image->slide, 0x1b61ec8, 0x38c3ec, 0x338300,
                       0xc81d88, 0xc856dc, clip(Layout::Studio2104,
                       {0xb0966c, 0x1bdb810, 0xc84b94, 0x11c1c7350, 0x1e392c0, 0x1b73bc8, 0x2a8bfc,
                        0x1b49e60, 0x1c83da0, 0x104c270})};
    case ImageKind::Studio2120:
        return Binding{image->slide, 0x1b7a028, 0x38fd54, 0x33a264,
                       0xc90c90, 0xc945e4, clip(Layout::Studio2120,
                       {0xb16cd8, 0x1bf45b8, 0xc93a9c, 0x11e060af0, 0x1e522c0, 0x1b8c230, 0x2aa7b4,
                        0x1b61e70, 0x1c9cdb0, 0x10612f8})};
    case ImageKind::Studio20:
        return Binding{image->slide, 0x1b51f08, 0, 0, 0xc826fc, 0xc86064, {}, 0x220, 0xbe0};
    }
    return {};
}
} // namespace Unbound::MacNativeFairlightLaneBinding
