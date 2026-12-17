// SPDX-License-Identifier: MIT
#pragma once
#include "nativelanerecord.h"
#include <map>
#include <string>
#include <tuple>

namespace Unbound::WindowsNativeLaneHistory {
// The stock metadata action copies the input map before returning. BtString
// values are constructed and destroyed by the same Resolve image that owns
// their text. The map nodes themselves remain owned by this module.
class NativeString {
  public:
    explicit NativeString(const std::string &bytes) {
        using Construct = void *(*)(void *, const std::string *);
        reinterpret_cast<Construct>(image() + 0x573abe0)(this, &bytes);
    }
    ~NativeString() { reinterpret_cast<void (*)(void *)>(image() + 0x57398f0)(this); }
    bool operator<(const NativeString &other) const {
        return length == other.length ? std::memcmp(data, other.data, length) < 0 : length < other.length;
    }
  private:
    Q_DISABLE_COPY(NativeString)
    static quintptr image() { return WindowsNativeEditTrackIdentity::supportedImageBase(); }
    const char *data = nullptr;
    quint32 allocated = 0;
    char inlineText[32]{};
    quint32 length = 0;
    quint32 flags = 0;
};

inline bool replace(const WindowsNativeTimelineIdentity::Identity &owner,
                    const QByteArray &expected, const QByteArray &updated) {
    using namespace WindowsNativeEditTrackIdentity;
    using WindowsNativeLaneRecord::manifest;
    const auto image = supportedImageBase();
    if (!image || updated.size() > WindowsNativeLaneRecord::maximumBytes || updated.contains('\0') ||
        !owner.mediaPoolHandle || manifest(owner) != std::optional<QByteArray>{expected}) return false;
    if (expected == updated) return true;

    quintptr target = 0;
    quint8 flags = 1;
    if (!read(owner.mediaPoolHandle, 0, target) || target != quintptr(owner.mediaPoolItem.data()) ||
        !read(owner.mediaPoolHandle, 0x20, flags) || flags != 0) return false;

    using GetStack = void *(*)();
    void *const stack = reinterpret_cast<GetStack>(image + 0xfbebe0)();
    quintptr table = 0;
    if (quintptr(stack) != image + 0x1b32c1f0 || !read(quintptr(stack), 0, table) ||
        table != image + 0x7b103a0) return false;

    using Fields = std::map<NativeString, NativeString>;
    static_assert(sizeof(NativeString) == 56 && sizeof(Fields) == 16 && sizeof(std::string) == 32,
                  "Resolve Studio Windows x64 release STL layout required");
    Fields fields;
    fields.emplace(std::piecewise_construct,
                   std::forward_as_tuple(std::string(WindowsNativeLaneRecord::key)),
                   std::forward_as_tuple(updated.toStdString()));
    struct ItemRange { const quintptr *begin, *end, *capacity; };
    const quintptr handle = owner.mediaPoolHandle;
    const ItemRange items{&handle, &handle + 1, &handle + 1};
    using Submit = bool (*)(void *, const ItemRange *, const Fields *);
    const auto submit = reinterpret_cast<Submit>(image + 0x1e59a20);
    return submit(stack, &items, &fields) && manifest(owner) == std::optional<QByteArray>{updated};
}
} // namespace Unbound::WindowsNativeLaneHistory
