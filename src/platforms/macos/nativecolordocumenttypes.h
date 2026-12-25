// SPDX-License-Identifier: MIT
#pragma once

#include "nativeimageverification.h"
#include <array>
#include <optional>

namespace Unbound::MacNativeColorDocumentTypes {
enum class Layout { Baseline, Beta21, Studio20, Studio2121, Studio2122, Studio2100, Studio2104, Studio2120 };

struct Types {
    Layout layout;
    std::uintptr_t slide;
    std::uintptr_t trackVtable;
    std::uintptr_t sequenceVtable;
    std::uintptr_t sequenceCollectionVtable;
    std::uintptr_t timelineVtable;
    std::uintptr_t serviceVtable;
    std::size_t trackSequenceOffset;
    quint8 expiredMask;
    std::uintptr_t timelineItemVtable;
    std::uintptr_t metadataVtable;
    std::size_t itemBlobOffset;
    std::size_t metadataAccessorSlot;
    std::uintptr_t metadataAccessor;
    std::uintptr_t emptyMetadata;
    std::uintptr_t prepareMetadataWrite;
    std::uintptr_t editLayerVtable;
    std::array<std::uintptr_t, 3> timelineItemTables;
    std::uintptr_t serviceState = 0;
};

inline std::optional<Types> resolve() {
    using namespace MacNativeImageVerification;
    const auto &current = supportedImage();
    if (current.valid)
        return Types{Layout::Baseline, current.slide, documentTrackVtable, documentSequenceVtable, 0x11d2d73c8ULL,
                     0x11d2da0c8ULL, 0x11d4d8650ULL, 0x158, 1,
                     0x11d2d5710ULL, 0x11d2ba650ULL,
                     0x258, 0x400, 0x1007bdcc8ULL, 0x11d8b4b28ULL, 0x10410cd44ULL, 0x11d4779b0ULL,
                     {0x11d2d78f0ULL, 0x11d2d9908ULL, 0x11d2d8938ULL}};

    // Class identity comes from the Qt metaobjects behind both vtables. The
    // Sequence property getter independently identifies the weak reference.
    static const auto beta = verifyImage(
        "65cf84b451ef80c0a62e19f95e33bcaa41dddee047e12ab80e1245424f339a48", 478465808);
    if (beta.valid)
        return Types{Layout::Beta21, beta.slide, 0x11b3efeb8ULL, 0x11b3edd30ULL, 0x11b3ee078ULL,
                     0x11b3f0d60ULL, 0x11b5e5ed0ULL, 0x150, 1,
                     0x11b3ec3c0ULL, 0x11b3d16f0ULL,
                     0x258, 0x400, 0x1007a4a00ULL, 0x11b986ae8ULL, 0x103fb8d74ULL, 0x11b5879d8ULL,
                     {0x11b3ee5a0ULL, 0x11b3f05a8ULL, 0x11b3ef5e0ULL}};

    static const auto studio20 = verifyImage(
        "e62ee24ea8292a4ad0e102e2a3fe7f0d3a1acc0f69ef5a157ffce4bcc6bc046c", 505674784);
    if (studio20.valid)
        return Types{Layout::Studio20, studio20.slide, 0x11cd02a10ULL, 0x11cd008f0ULL, 0x11cd00c30ULL,
                     0x11cd03888ULL, 0x11ced84d8ULL, 0x150, 0xff,
                     0x11ccfefb0ULL, 0x11cce5d10ULL,
                     0x298, 0x3e0, 0x10093c034ULL, 0x11d20fec8ULL, 0x105477e1cULL, 0x11ce6c9b0ULL,
                     {0x11cd01148ULL, 0x11cd030f0ULL, 0x11cd02158ULL}};

    // Resolve Studio 21.2.1 build 7 (Apple Silicon).
    static const auto studio2121 = verifyImage(
        "0650fb626b01310ff585d7184294f5066e889f37b5d678f6a4cf1032543beb84", 499129376);
    if (studio2121.valid)
        return Types{Layout::Studio2121, studio2121.slide, 0x11d3bf430ULL, 0x11d3bd298ULL, 0x11d3bd5e0ULL,
                     0x11d3c02e0ULL, 0x11d5bf5b8ULL, 0x158, 1,
                     0x11d3bb928ULL, 0x11d3a0868ULL,
                     0x258, 0x400, 0x1007c1a20ULL, 0x11d999748ULL,
                     0x10412c340ULL, 0x11d55e3e8ULL, {0x11d3bdb08ULL, 0x11d3bfb20ULL, 0x11d3beb50ULL},
                     0x11d7dea58ULL};
    // Resolve Studio 21.2.2 build 9. The Qt property getters confirm the
    // document links and the media pool item's native metadata accessor.
    static const auto studio2122 = verifyImage(
        "1b336fb883c11971204af3428da2db8a0fb3407978c49a824db3cd6359511258", 499343984);
    if (studio2122.valid)
        return Types{Layout::Studio2122, studio2122.slide, 0x11d3f3450ULL, 0x11d3f12b8ULL, 0x11d3f1600ULL,
                     0x11d3f4300ULL, 0x11d5f38d8ULL, 0x158, 1,
                     0x11d3ef948ULL, 0x11d3d4888ULL,
                     0x258, 0x400, 0x1007c3ef0ULL, 0x11d9cd7d0ULL,
                     0x104138bd8ULL, 0x11d592708ULL, {0x11d3f1b28ULL, 0x11d3f3b40ULL, 0x11d3f2b70ULL},
                     0x11d812a58ULL};
    // Resolve Studio 21.0 build 48, distinct from the public beta.
    static const auto studio2100 = verifyImage(
        "50d482305d511bfd5ed097c5014aa7ce6bd00d20730cdd57509699d97453bae0", 480054352);
    if (studio2100.valid)
        return Types{Layout::Studio2100, studio2100.slide, 0x11b55c6e0ULL, 0x11b55a558ULL,
                     0x11b55a8a0ULL, 0x11b55d588ULL, 0x11b755ba8ULL, 0x150, 1,
                     0x11b558be8ULL, 0x11b53dc08ULL, 0x258, 0x400, 0x1007ae398ULL,
                     0x11bafc6e8ULL, 0x10400af0cULL, 0x11b6f75d8ULL,
                     {0x11b55be08ULL, 0x11b55adc8ULL, 0x11b55cdd0ULL}};
    static const auto studio2104 = verifyImage(
        "62aefebdd43903965b085e1c0d391f9641c08fbc9cd68eacbe3df59c693137d6", 480068064);
    if (studio2104.valid)
        return Types{Layout::Studio2104, studio2104.slide, 0x11b5745a8, 0x11b572410, 0x11b572758,
                     0x11b575458, 0x11b76bf20, 0x150, 1, 0x11b570aa0, 0x11b555ac8,
                     0x258, 0x400, 0x1007b1058, 0x11bb10e68, 0x103ff4724, 0x11b70da38,
                     {0x11b572c80, 0x11b574c98, 0x11b573cc8}};
    static const auto studio2120 = verifyImage(
        "95ad56280c0a5c2498c79e99e7d287713e014a663a90a3e96dd353967d1999c3", 512496544);
    if (studio2120.valid)
        return Types{Layout::Studio2120, studio2120.slide, 0x11d3bd170, 0x11d3bafd8, 0x11d3bb320,
                     0x11d3be020, 0x11d5bd2e8, 0x158, 1, 0x11d3b9668, 0x11d39e5a8,
                     0x258, 0x400, 0x1007c0f0c, 0x11d999338, 0x104123f78, 0x11d55c118,
                     {0x11d3bb848, 0x11d3bd860, 0x11d3bc890}, 0x11d7de9e8};
    return std::nullopt;
}
} // namespace Unbound::MacNativeColorDocumentTypes
