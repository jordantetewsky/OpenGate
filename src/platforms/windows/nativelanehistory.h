// SPDX-License-Identifier: MIT
#pragma once
#include "nativelanerecord.h"
#include "nativebtstring.h"
#include "nativehistorytransaction.h"
#include <map>
#include <string>
#include <tuple>

namespace Unbound::WindowsNativeLaneHistory {
using WindowsNativeMetadataMap::NativeString;

inline bool replace(const WindowsNativeTimelineIdentity::Identity &owner,
                    const QByteArray &expected, const QByteArray &updated) {
    using namespace WindowsNativeEditTrackIdentity;
    using WindowsNativeLaneRecord::manifest;
    const auto native = WindowsNativeImageIdentity::document();
    if (!native || updated.size() > WindowsNativeLaneRecord::maximumBytes || updated.contains('\0') ||
        !owner.mediaPoolHandle || manifest(owner) != std::optional<QByteArray>{expected}) return false;
    if (expected == updated) return true;

    quintptr target = 0;
    quint8 flags = 1;
    if (!read(owner.mediaPoolHandle, 0, target) || target != quintptr(owner.mediaPoolItem.data()) ||
        !read(owner.mediaPoolHandle, 0x20, flags) || flags != 0) return false;

    auto stack = WindowsNativeHistory::stack(native);
    if (!stack) return false;

    using Fields = std::map<NativeString, NativeString>;
    static_assert(sizeof(Fields) == 16,
                  "Resolve Studio Windows x64 release STL layout required");
    Fields fields;
    fields.emplace(std::piecewise_construct,
                   std::forward_as_tuple(std::string(WindowsNativeLaneRecord::key)),
                   std::forward_as_tuple(updated.toStdString()));
    struct ItemRange { const quintptr *begin, *end, *capacity; };
    const quintptr handle = owner.mediaPoolHandle;
    const ItemRange items{&handle, &handle + 1, &handle + 1};
    using Submit = bool (*)(void *, const ItemRange *, const Fields *);
    const auto submit = reinterpret_cast<Submit>(native.base + native.profile->writeMetadata);
    return submit(stack, &items, &fields) && manifest(owner) == std::optional<QByteArray>{updated};
}
} // namespace Unbound::WindowsNativeLaneHistory
