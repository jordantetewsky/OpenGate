// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolormetadatabinding.h"
#include "nativecolorhistory.h"

namespace Unbound::MacClipColor {
// Private calls are selected only after the entire ARM64 image is verified.
// Clip fields and third-party source metadata use separate native maps.
struct Profile {
    NativeClipIdentity::Layout identity;
    std::uintptr_t blobTable, metadataTable;
    struct Source {
        std::uintptr_t view, audio, video, videoAccessor, videoEmpty, audioAccessor, audioEmpty;
    } source;
    MacNativeColorMetadata::Functions fields;
    MacNativeHistory::Binding history;
    std::uintptr_t notify, refresh, setColor, colorName, lookup, release;
};

inline std::optional<Profile> resolveProfile() {
    using namespace MacNativeColorDocumentTypes;
    const auto types = resolve();
    const auto history = colorHistoryBinding();
    if (!types || !history) return {};
    auto fields = thirdPartyMetadata(*types);
    if (!fields) return {};
    Profile profile{};
    profile.history = *history;
    profile.identity.model = types->timelineItemTables;
    if (types->layout == Layout::Studio2120 || types->layout == Layout::Studio2121 ||
        types->layout == Layout::Studio2122)
        profile.identity.mediaLink = 0x500;
    profile.metadataTable = types->metadataVtable;
    // Each verified layout has adjacent ClipFields and ThirdParty accessors.
    fields->lookup -= 0x45c;
    fields->writer -= 0x45c;
    fields->mapGetter -= 0x51c;
    fields->missing -= 0x38;
    fields->mapOffset = 0x8;
    profile.fields = *fields;
    switch (types->layout) {
    case Layout::Baseline:
        profile.source = {0x11d43d4b8, 0x11d2d0520, 0x11d2d5ce0, 0x1007c7c54, 0x11d8b4ff0, 0x10064d5ac, 0x11d8b0ba8};
        profile.fields = MacNativeColorMetadata::baseline(types->slide, MacNativeColorMetadata::Map::ClipFields);
        profile.blobTable = 0x11d2cefb0;
        profile.notify = 0x102bedc6c;
        profile.refresh = 0x10043d4d4;
        profile.setColor = 0x104b36754;
        profile.colorName = 0x100520014;
        profile.lookup = 0x100c08dc0;
        profile.release = 0x1049483c4;
        break;
    case Layout::Studio2121:
        profile.source = {0x11d523ee8, 0x11d3b6738, 0x11d3bbef8, 0x1007cb9ac, 0x11d999c10, 0x100650b24, 0x11d9957c8};
        profile.identity.ui = {0x11d55a6c8, 0x11d557760, 0x11d55f1a8};
        profile.identity.proxy = 0x11d5ccea8;
        profile.blobTable = 0x11d3b51c8;
        profile.notify = 0x102c056cc;
        profile.refresh = 0x10043fdcc;
        profile.setColor = 0x104b5b45c;
        profile.colorName = 0x1005225d0;
        profile.lookup = 0x100c0d794;
        profile.release = 0x10496ab30;
        break;
    case Layout::Studio2122:
        profile.source = {0x11d558208, 0x11d3ea758, 0x11d3eff18, 0x1007cde7c, 0x11d9cdc98, 0x1006529e4, 0x11d9c9850};
        profile.identity.ui = {0x11d58e9e8, 0x11d58ba80, 0x11d5934c8};
        profile.identity.proxy = 0x11d6011c8;
        profile.blobTable = 0x11d3e91e8;
        profile.notify = 0x102c11934;
        profile.refresh = 0x100441390;
        profile.setColor = 0x104b67d84;
        profile.colorName = 0x100524490;
        profile.lookup = 0x100c0fc58;
        profile.release = 0x104977440;
        break;
    case Layout::Beta21:
        profile.source = {0x11b54e9f8, 0x11b3e71d0, 0x11b3ec990, 0x1007ae964, 0x11b986fa8, 0x10063b744, 0x11b982cb0};
        profile.identity.ui = {0x11b583cb8, 0x11b580d50, 0x11b588798};
        profile.identity.proxy = 0x11b5f3708;
        profile.blobTable = 0x11b3e5c60;
        profile.notify = 0x102b630e0;
        profile.refresh = 0x1004349c8;
        profile.setColor = 0x1049ae718;
        profile.colorName = 0x100514e40;
        profile.lookup = 0x100bdca60;
        profile.release = 0x1047ccd5c;
        break;
    case Layout::Studio2100:
        profile.source = {0x11b6bd508, 0x11b5539f8, 0x11b5591b8, 0x1007b82fc, 0x11bafcba8, 0x100641474, 0x11baf8878};
        profile.identity.ui = {0x11b6f38b8, 0x11b6f0950, 0x11b6f8398};
        profile.identity.proxy = 0x11b763428;
        profile.blobTable = 0x11b552488;
        profile.notify = 0x102b72ac4;
        profile.refresh = 0x100437d78;
        profile.setColor = 0x104a08bf0;
        profile.colorName = 0x100518650;
        profile.lookup = 0x100be9dc8;
        profile.release = 0x1048278f4;
        break;
    case Layout::Studio2104:
        profile.source = {0x11b6d3bc0, 0x11b56b8b0, 0x11b571070, 0x1007bafbc, 0x11bb11328,
                          0x100643be4, 0x11bb0cff8};
        profile.identity.ui = {0x11b709d18, 0x11b706db0, 0x11b70e7f8};
        profile.identity.proxy = 0x11b779ca8;
        profile.blobTable = 0x11b56a340;
        profile.notify = 0x102b55058;
        profile.refresh = 0x1004393c8;
        profile.setColor = 0x1049f37fc;
        profile.colorName = 0x100519ed0;
        profile.lookup = 0x100becfa8;
        profile.release = 0x104812454;
        break;
    case Layout::Studio2120:
        profile.source = {0x11d521c18, 0x11d3b4478, 0x11d3b9c38, 0x1007cae98, 0x11d999800,
                          0x10065044c, 0x11d9953b8};
        profile.identity.ui = {0x11d5583f8, 0x11d555490, 0x11d55ced8};
        profile.identity.proxy = 0x11d5cad28;
        profile.blobTable = 0x11d3b2f08;
        profile.notify = 0x102bfdc50;
        profile.refresh = 0x10043f70c;
        profile.setColor = 0x104b51908;
        profile.colorName = 0x100521ef8;
        profile.lookup = 0x100c0cda0;
        profile.release = 0x104961d08;
        break;
    default:
        return {};
    }
    return profile;
}
inline const std::optional<Profile> &profile() {
    static const auto verified = resolveProfile();
    return verified;
}
} // namespace Unbound::MacClipColor
