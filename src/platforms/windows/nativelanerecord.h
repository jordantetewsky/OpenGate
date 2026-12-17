// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelineidentity.h"
#include <cstring>
#include <optional>

namespace Unbound::WindowsNativeLaneRecord {
inline constexpr char key[] = "com.cinewaltz.opengate.lane-color.v1";
inline constexpr int maximumBytes = 256 * 1024;

// Read one value from Resolve's BtMediaMetadata third-party map. The Windows
// tree sorts first by byte count, then by unsigned bytes of equal-length keys.
inline std::optional<QByteArray> lookup(quintptr metadata) {
    using WindowsNativeEditTrackIdentity::read;
    quintptr sentinel = 0, node = 0;
    quint8 nil = 0;
    if (!read(metadata, 0x30, sentinel) || !read(sentinel, 0x19, nil) || nil != 1 ||
        !read(sentinel, 8, node)) return {};

    for (int depth = 0; depth < 64 && node != sentinel; ++depth) {
        quint32 keyLength = 0;
        if (!read(node, 0x19, nil) || nil != 0 || !read(node, 0x4c, keyLength)) return {};
        constexpr quint32 wantedLength = sizeof(key) - 1;
        int comparison = keyLength < wantedLength ? -1 : 1;
        if (keyLength == wantedLength) {
            quintptr bytes = 0;
            char name[wantedLength]{};
            if (!read(node, 0x20, bytes) || !read(bytes, 0, name)) return {};
            comparison = std::memcmp(name, key, wantedLength);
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

inline std::optional<QByteArray> manifest(const WindowsNativeTimelineIdentity::Identity &owner) {
    using namespace WindowsNativeEditTrackIdentity;
    constexpr quintptr itemVtable = 0x8993320;
    constexpr quintptr blobVtable = 0x89181f8;
    constexpr quintptr metadataVtable = 0x8901140;
    constexpr quintptr accessor = 0x5ca6760;
    const auto image = supportedImageBase();
    if (!image || !qApp || QThread::currentThread() != qApp->thread() ||
        owner.mediaPoolItemId.isEmpty() || !owner.mediaPoolItem) return {};
    const auto media = quintptr(owner.mediaPoolItem.data());
    quintptr table = 0, dispatch = 0;
    if (!read(media, 0, table) || table != image + itemVtable ||
        !read(table, 0x3b0, dispatch) || dispatch != image + accessor) return {};
    const auto itemBlob = [&] { return WindowsNativeTimelineIdentity::linked(media, 0x248); };
    const auto blob = itemBlob();
    if (blob && (!read(blob, 0, table) || table != image + blobVtable ||
                 !read(table, 0x250, dispatch) || dispatch != image + 0x5c51b90)) return {};

    using Accessor = const void *(*)(QObject *);
    const auto metadata = quintptr(reinterpret_cast<Accessor>(image + accessor)(owner.mediaPoolItem.data()));
    if (!owner.mediaPoolItem || itemBlob() != blob) return {};
    if (!blob && metadata == image + 0x1b56eea0) return QByteArray{};
    if (!blob || metadata != blob + 0x198 || !read(metadata, 0, table) || table != image + metadataVtable)
        return {};
    auto result = lookup(metadata);
    return owner.mediaPoolItem && itemBlob() == blob ? result : std::nullopt;
}
} // namespace Unbound::WindowsNativeLaneRecord
