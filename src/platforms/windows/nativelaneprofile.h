// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace Unbound::WindowsNativeLaneProfile {
struct Image {
    std::uint32_t timestamp;
    std::uint32_t size;
    std::uint32_t checksum;
    constexpr bool operator==(const Image &other) const {
        return timestamp == other.timestamp && size == other.size && checksum == other.checksum;
    }
};

struct Document {
    Image image;
    std::uintptr_t layer, track, sequence, container, timeline, media, service, serviceState;
    std::array<std::uintptr_t, 3> clipTypes;
    std::size_t trackSequence, sequenceContainer;
    std::array<std::size_t, 3> trackVectors;
    std::uintptr_t blob, metadata, readMetadata, readBlob, emptyMetadata;
    std::size_t mediaBlobOffset, readMetadataSlot, readBlobSlot;
    std::uintptr_t historyGetter, historyObject, historyTable, historyMeta, writeMetadata;
    std::uintptr_t constructString, destroyString;
};

// Identities come from the shipped x64 images. The native metadata action,
// its history owner and the two metadata dispatch slots are checked separately.
inline constexpr Document studio2111{
    {0x6abdeef4, 0x250fd000, 0x249c7ce0},
    0x7ce65f0, 0x898a450, 0x89876c8, 0x8997fe8, 0x898c220, 0x8993320, 0x8897cc0, 0x1b329908,
    {0x8980df8, 0x8995870, 0x8983a58}, 0x150, 0x448, {0x100, 0x118, 0x130},
    0x89181f8, 0x8901140, 0x5ca6760, 0x5c51b90, 0x1b56eea0, 0x248, 0x3b0, 0x250,
    0xfbebe0, 0x1b32c1f0, 0x7b103a0, 0x1af99db8, 0x1e59a20, 0x573abe0, 0x57398f0
};

inline constexpr Document studio2033{
    {0x6a0b9bf2, 0x2717f000, 0x262efbbb},
    0xb3acbf8, 0xbefc360, 0xbef9018, 0xbf096e0, 0xbefce90, 0xbf049a8, 0xbe3abf0, 0x1ca53498,
    {0xbef31e8, 0xbf070c0, 0xbef56c8}, 0x148, 0x440, {0x100, 0x118, 0x130},
    0xbe8bd78, 0xbe74358, 0x7d9cab0, 0x7d4fe50, 0x1d1edc90, 0x288, 0x3a8, 0x248,
    0x3c1e480, 0x1ca61240, 0xb22bd20, 0x1c7634c8, 0x4831cd0, 0x78b2e10, 0x78b1b20
};

inline constexpr Document studio2122{
    {0x6b1bedd9, 0x2525e000, 0x24b1fde9},
    0x7dbda80, 0x8a6c6f0, 0x8a687f8, 0x8a7a288, 0x8a6e4c0, 0x8a755c0, 0x89725e0, 0x1b43ebb8,
    {0x8a630b8, 0x8a77b10, 0x8a65eb8}, 0x150, 0x448, {0x100, 0x118, 0x130},
    0x89fa488, 0x89e33b0, 0x5d63d70, 0x5d0f2c0, 0x1b68d6a0, 0x248, 0x3b0, 0x250,
    0xfee540, 0x1b4414a0, 0x7be7508, 0x1b0ade30, 0x1e8c360, 0x57f4fc0, 0x57f3cd0
};

inline constexpr Document studio2100{
    {0x6a224439, 0x2303a000, 0x22918749},
    0x794ce08, 0x8581c00, 0x857ee28, 0x858f118, 0x85839e0, 0x858a790, 0x849ba10, 0x195e9b18,
    {0x8578668, 0x858d080, 0x857b318}, 0x148, 0x448, {0x100, 0x118, 0x130},
    0x85100e8, 0x84f67e8, 0x591dd70, 0x58ccff0, 0x19826bd0, 0x248, 0x3b0, 0x250,
    0xea1a30, 0x195ec370, 0x7779c30, 0x1926bcc8, 0x1cd5150, 0x53c5790, 0x53c44a0
};

inline constexpr Document studio2000{
    {0x68344fc6, 0x2641d000, 0x25615685},
    0xaa61ec8, 0xb58b890, 0xb587fe8, 0xb598420, 0xb58c3e0, 0xb593728, 0xb4ce070, 0x1c040490,
    {0xb582268, 0xb595e20, 0xb584708}, 0x148, 0x440, {0x100, 0x118, 0x130},
    0xb51b318, 0xb507810, 0x778a800, 0x7740a00, 0x1c750870, 0x278, 0x3a0, 0x248,
    0x372b720, 0x1c04d370, 0xa91f140, 0x1bd22170, 0x41834d0, 0x72c1200, 0x72c0170
};

constexpr const Document *document(Image image) {
    for (const auto *profile : {&studio2111, &studio2033, &studio2122, &studio2100, &studio2000})
        if (image == profile->image) return profile;
    return nullptr;
}
} // namespace Unbound::WindowsNativeLaneProfile
