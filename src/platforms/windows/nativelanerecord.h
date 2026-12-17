// SPDX-License-Identifier: MIT
#pragma once
#include "nativetimelineidentity.h"
#include "nativemetadatamap.h"
#include <optional>

namespace Unbound::WindowsNativeLaneRecord {
inline constexpr char key[] = "com.cinewaltz.opengate.lane-color.v1";
inline constexpr int maximumBytes = 256 * 1024;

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
    auto result = WindowsNativeMetadataMap::lookup(metadata, 0x30, key, maximumBytes);
    return owner.mediaPoolItem && itemBlob() == blob ? result : std::nullopt;
}
} // namespace Unbound::WindowsNativeLaneRecord
