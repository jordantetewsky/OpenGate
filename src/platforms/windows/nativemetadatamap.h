// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"
#include <cstring>
#include <optional>

namespace Unbound::WindowsNativeMetadataMap {
// Read one value from a verified Resolve BtMediaMetadata map. The Windows
// tree sorts first by byte count, then by unsigned bytes of equal-length keys.
inline std::optional<QByteArray> lookup(quintptr metadata, size_t map,
                                        const QByteArray &key, quint32 maximumBytes) {
    using WindowsNativeEditTrackIdentity::read;
    quintptr sentinel = 0, node = 0;
    quint8 nil = 0;
    if (!read(metadata, map, sentinel) || !read(sentinel, 0x19, nil) || nil != 1 ||
        !read(sentinel, 8, node)) return {};

    for (int depth = 0; depth < 64 && node != sentinel; ++depth) {
        quint32 keyLength = 0;
        if (!read(node, 0x19, nil) || nil != 0 || !read(node, 0x4c, keyLength)) return {};
        const auto wantedLength = quint32(key.size());
        int comparison = keyLength < wantedLength ? -1 : 1;
        if (keyLength == wantedLength) {
            quintptr bytes = 0;
            char name[96]{};
            SIZE_T copied = 0;
            if (!wantedLength || wantedLength > sizeof(name) || !read(node, 0x20, bytes) || !bytes ||
                !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(bytes),
                                   name, wantedLength, &copied) || copied != wantedLength) return {};
            comparison = std::memcmp(name, key.constData(), wantedLength);
        }
        if (comparison == 0) {
            quintptr bytes = 0;
            quint32 length = 0;
            if (!read(node, 0x58, bytes) || !read(node, 0x84, length) || length > maximumBytes) return {};
            if (length == 0) return QByteArray{};
            QByteArray result(static_cast<int>(length), Qt::Uninitialized);
            SIZE_T copied = 0;
            if (!bytes || !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(bytes),
                                             result.data(), length, &copied) || copied != length)
                return {};
            return result;
        }
        if (!read(node, comparison < 0 ? 0x10 : 0, node)) return {};
    }
    return node == sentinel ? std::optional<QByteArray>{QByteArray{}} : std::nullopt;
}

} // namespace Unbound::WindowsNativeMetadataMap
