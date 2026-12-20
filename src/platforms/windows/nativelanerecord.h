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
    const auto native = WindowsNativeImageIdentity::document();
    if (!native || !qApp || QThread::currentThread() != qApp->thread() ||
        owner.mediaPoolItemId.isEmpty() || !owner.mediaPoolItem) return {};
    const auto image = native.base;
    const auto &profile = *native.profile;
    const auto media = quintptr(owner.mediaPoolItem.data());
    quintptr table = 0, dispatch = 0;
    if (!read(media, 0, table) || table != image + profile.media ||
        !read(table, profile.readMetadataSlot, dispatch) || dispatch != image + profile.readMetadata) return {};
    const auto itemBlob = [&] { return WindowsNativeTimelineIdentity::linked(media, profile.mediaBlobOffset); };
    const auto blob = itemBlob();
    if (blob && (!read(blob, 0, table) || table != image + profile.blob ||
                 !read(table, profile.readBlobSlot, dispatch) || dispatch != image + profile.readBlob)) return {};

    using Accessor = const void *(*)(QObject *);
    const auto metadata = quintptr(reinterpret_cast<Accessor>(image + profile.readMetadata)(owner.mediaPoolItem.data()));
    if (!owner.mediaPoolItem || itemBlob() != blob) return {};
    if (!blob && metadata == image + profile.emptyMetadata) return QByteArray{};
    if (!blob || metadata != blob + 0x198 || !read(metadata, 0, table) || table != image + profile.metadata)
        return {};
    auto result = WindowsNativeMetadataMap::lookup(metadata, 0x30, key, maximumBytes);
    return owner.mediaPoolItem && itemBlob() == blob ? result : std::nullopt;
}
} // namespace Unbound::WindowsNativeLaneRecord
