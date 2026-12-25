// SPDX-License-Identifier: MIT
#pragma once

#include "nativeimageverification.h"
#include "nativeimportslot.h"
#include <algorithm>
#include <array>
#include <optional>

namespace Unbound::MacNativeFairlightColorImage {
enum class ImageKind { Baseline, Beta21, Studio20, Studio2121, Studio2122, Studio2100, Studio2104, Studio2120 };

struct Binding {
    ImageKind kind;
    std::uintptr_t slide;
    std::uintptr_t trackVtable;
    std::uintptr_t paintSlot;
    std::uintptr_t paint;
    std::array<std::uintptr_t, 4> backgroundCalls;
    qint32 flexDspKind = 25;

    bool isBackgroundCall(std::uintptr_t call) const {
        return call &&
            std::find(backgroundCalls.begin(), backgroundCalls.end(), call) != backgroundCalls.end();
    }
};

inline std::uintptr_t importSlot(std::uintptr_t expected) {
    const auto index = MacNativeImageVerification::fairlightImageIndex();
    return index ? MacNativeImportSlot::find(*index, expected) : 0;
}

inline std::optional<Binding> resolve() {
    using namespace MacNativeImageVerification;
    const auto current = supportedFairlightImage();
    if (current.valid)
        return Binding{ImageKind::Baseline, current.slide, 0x1b70b80, 0x1b70bd8, 0x1d8c44,
                       {0x1d8848, 0x1d88b8, 0x1d89d0, 0x1d8a44}};

    // Resolve 21.0 Public Beta 1 build 20. The secondary paint thunk and
    // QColor overload slot were verified in the Apple Silicon slice.
    const auto index = fairlightImageIndex();
    if (!index) return {};
    static const auto beta = verifyImage(
        "cd06a610c85ec2ec09bd066ba4c162fb5634b53a15070c2ecf4b3014085a9296", 32252896, *index);
    if (beta.valid)
        return Binding{ImageKind::Beta21, beta.slide, 0x1b58b70, 0x1b58bc8, 0x1d7eac,
                       {0x1d7aa4, 0x1d7b14, 0x1d7c2c, 0x1d7ca0}};

    // Resolve Studio 20.3.3 build 10. Only the background calls matched
    // to the existing paint roles participate in the replacement.
    static const auto studio20 = verifyImage(
        "690ecf08f083837f2a100034a21b4baf482b6513d7fcc517b758f00fa9a0f510", 32390288, *index);
    if (studio20.valid)
        return Binding{ImageKind::Studio20, studio20.slide, 0x1b4cb30, 0x1b4cb88, 0x1dc9e8,
                       {0x1dc7e4, 0x1dc858, 0x1dc958}, 7};

    static const auto studio2122 = verifyImage(
        "336b186d4d6c49f031a60be12aad3a5c8b41ad496b14410b10253c7ad398b9e0", 32437680, *index);
    if (studio2122.valid)
        return Binding{ImageKind::Studio2122, studio2122.slide, 0x1b78c98, 0x1b78cf0, 0x1d9e38,
                       {0x1d9a3c, 0x1d9aac, 0x1d9bc4, 0x1d9c38}};
    static const auto studio2121 = verifyImage(
        "1c4f03fde749e33dc18fb29c1aeffad9ead30690166c356a7a5320c1588f7c2c", 32437680, *index);
    if (studio2121.valid)
        return Binding{ImageKind::Studio2121, studio2121.slide, 0x1b78c98, 0x1b78cf0, 0x1d9e38,
                       {0x1d9a3c, 0x1d9aac, 0x1d9bc4, 0x1d9c38}};
    static const auto studio2100 = verifyImage(
        "c06daae72083aa9363fc697433b0ff22257bb6fda87d937136f62100aa2e2bc1", 32269136, *index);
    if (studio2100.valid)
        return Binding{ImageKind::Studio2100, studio2100.slide, 0x1b5cb70, 0x1b5cbc8, 0x1d82ec,
                       {0x1d7ef0, 0x1d7f60, 0x1d8078, 0x1d80ec}};
    static const auto studio2104 = verifyImage(
        "6c73b9d183694d32616553f7eb66760f1fb4d7694324450c4e36c0bdb0044d8e", 32269152, *index);
    if (studio2104.valid)
        return Binding{ImageKind::Studio2104, studio2104.slide, 0x1b5cb70, 0x1b5cbc8, 0x1d82ec,
                       {0x1d7ef0, 0x1d7f60, 0x1d8078, 0x1d80ec}};
    static const auto studio2120 = verifyImage(
        "89c613fc0dab7115df9cf0939b99cb4536df44e062ac2f4d54893d9f7391f00e", 32372000, *index);
    if (studio2120.valid)
        return Binding{ImageKind::Studio2120, studio2120.slide, 0x1b74c98, 0x1b74cf0, 0x1d9bc8,
                       {0x1d97cc, 0x1d983c, 0x1d9954, 0x1d99c8}};
    return std::nullopt;
}
} // namespace Unbound::MacNativeFairlightColorImage
