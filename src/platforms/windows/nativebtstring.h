// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"
#include <cstring>
#include <string>

namespace Unbound::WindowsNativeMetadataMap {
// Construct and destroy BtString in the Resolve image that owns its text.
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

static_assert(sizeof(NativeString) == 56 && sizeof(std::string) == 32,
              "Resolve Studio Windows x64 release STL layout required");
} // namespace Unbound::WindowsNativeMetadataMap
