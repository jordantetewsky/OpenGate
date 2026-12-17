// SPDX-License-Identifier: MIT
#pragma once
#include "nativelaneprofile.h"
#include <algorithm>

namespace Unbound::WindowsNativeFairlightProfile {
using WindowsNativeLaneProfile::Image;

struct RowClass {
    std::uintptr_t table, kind, ordinal, channel;
};

struct Profile {
    const WindowsNativeLaneProfile::Document *document;
    Image fairlight, graphics;
    std::uintptr_t canvas, controls;
    std::array<std::uintptr_t, 4> delegate;
    std::size_t delegatePointer, rowBounds, rowTrack, rowFlags, dirty;
    std::size_t kindSlot, ordinalSlot, channelSlot;
    int flexRowKind, flexDspKind;
    RowClass audio, group, bus;
    std::uintptr_t fillRenderer, fillPainter, fillFloats, pixmap;
    std::uintptr_t laneBackground, selectionBackground, headerStripe;
    std::array<std::uintptr_t, 8> headerBackgrounds;
    std::array<std::uintptr_t, 3> headerMarkers;
    std::uintptr_t mixerTable, mixerPaint;
    std::array<std::uintptr_t, 6> mixerBackgrounds;
};

inline constexpr Profile studio2111{
    &WindowsNativeLaneProfile::studio2111, {0x6abca13b, 0x3d23000, 0x1fcba22}, {0x6a9e7b3e, 0x2bb000, 0x2c637e},
    0x12d8f70, 0x12e0780, {0x12e0998, 0x12e09f8, 0x12e0a70, 0x12e0a98},
    0xc0, 0x100, 0x110, 0x128, 0xb98, 0x1b8, 0x388, 0x390, 9, 25,
    {0x1879cf8, 0x7e58a0, 0x7d8e00, 0}, {0x186cf68, 0x7e0e70, 0x7dff20, 0x7dffc0},
    {0x18a1830, 0xb8aad0, 0, 0xb8ab20},
    0x1273560, 0x1272d38, 0x1273268, 0x1272ee0, 0xb41cee, 0xb45c83, 0x46d24d,
    {0x46d588, 0x46d61c, 0x46d6a8, 0x46d6ed, 0x46d89f, 0x46da04, 0x46da3d, 0x46daa8},
    {0x46ced9, 0x46cef5, 0x46cf4e}, 0x12b7bf0, 0x1fdd00,
    {0x1fddee, 0x1fde6e, 0x1fdf83, 0x1fdff3, 0x1fe0e4, 0x1fe1f4}
};

inline constexpr Profile studio2033{
    &WindowsNativeLaneProfile::studio2033, {0x69967ab7, 0x3ceb000, 0}, {0x69285e8a, 0x289000, 0x292502},
    0x12b6b88, 0x12be028, {0x12be2a0, 0x12be300, 0x12be370, 0x12be398},
    0xc8, 0xf8, 0x108, 0x120, 0xba0, 0x190, 0x350, 0x358, 7, 7,
    {0x18550e8, 0x7bf700, 0x7b3ba0, 0}, {0x1848238, 0x7bad80, 0x7b9e50, 0x7b9ef0},
    {0x187c4c0, 0xb50430, 0, 0xb50480},
    0x1252560, 0x1251d40, 0x1252260, 0x1252270, 0xb0b811, 0xb0f7a3, 0x458808,
    {0x45883e}, {}, 0x12960a0, 0x1fc1c0, {0x1fc27d, 0x1fc2fb, 0x1fc348, 0x1fc3dc, 0x1fc44a}
};

inline constexpr Profile studio2122{
    &WindowsNativeLaneProfile::studio2122, {0x6b1bd5dc, 0x3d33000, 0x1fd44a0}, {0x6affb7f3, 0x2bb000, 0x2c2725},
    0x12de1b0, 0x12e5960, {0x12e5b78, 0x12e5bd8, 0x12e5c50, 0x12e5c78},
    0xc0, 0x100, 0x110, 0x128, 0xb98, 0x1b8, 0x390, 0x398, 9, 25,
    {0x187f288, 0x7e7230, 0x7da590, 0}, {0x18724c8, 0x7e2600, 0x7e16b0, 0x7e1750},
    {0x18a6f20, 0xb8e160, 0, 0xb8e1b0},
    0x1278570, 0x1277d48, 0x1278278, 0x1277ef0, 0xb4537e, 0xb49313, 0x46ddbd,
    {0x46e0f8, 0x46e18c, 0x46e218, 0x46e25d, 0x46e40f, 0x46e574, 0x46e5ad, 0x46e618},
    {0x46da49, 0x46da65, 0x46dabe}, 0x12bcde8, 0x1fe8e0,
    {0x1fe9ce, 0x1fea4e, 0x1feb63, 0x1febd3, 0x1fecc4, 0x1fedd4}
};

template <std::size_t N>
bool includes(const std::array<std::uintptr_t, N> &callers, std::uintptr_t caller) {
    return caller && std::find(callers.begin(), callers.end(), caller) != callers.end();
}

inline int nativeDspKind(const Profile &profile, int trackKind) {
    if (trackKind == profile.flexRowKind) return profile.flexDspKind;
    switch (trackKind) {
    case 4: return 1;
    case 8: return 3;
    case 5: return 6;
    case 6: return 5;
    case 7: return 7;
    default: return -1;
    }
}
} // namespace Unbound::WindowsNativeFairlightProfile
