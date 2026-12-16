// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipidentitysnapshot.h"
#include <QByteArray>

namespace Unbound::MacNativeColorMetadata {

// Access one OpenGate key in the BtMetadata map of a verified native owner.
struct Value { bool valid = false, present = false; QByteArray bytes; };
enum class Map { ClipFields, ThirdParty };
inline bool operator==(const Value &a, const Value &b) {
    return a.valid && b.valid && a.present == b.present && a.bytes == b.bytes;
}

// One bounded native BtString temporary. Allocation/constructor/destructor ABI
// comes from the retained exact-image canonical carrier, not a Qt shadow field.
class String {
  public:
    explicit String(std::uintptr_t slide) : slide(slide) {}
    bool initialize(const QByteArray &bytes) {
        if (initialized) return false;
        using Constructor = void *(*)(void *, const char *, int, bool);
        const auto result = reinterpret_cast<Constructor>(slide+0x100158a38ULL)(storage, bytes.constData(), bytes.size(), false);
        initialized = true;
        return result == storage;
    }
    ~String() { if (initialized) reinterpret_cast<void (*)(void *)>(slide+0x100158c50ULL)(storage); }
    const void *data() const { return storage; }
  private:
    Q_DISABLE_COPY(String)
    std::uintptr_t slide;
    alignas(16) unsigned char storage[56]{};
    bool initialized = false;
};

inline Value get(std::uintptr_t slide, std::uintptr_t metadata, const char *name,
                 int limit, const NativeClipIdentity::Reader &reader,
                 const std::function<bool()> &current, Map map = Map::ClipFields) {
    if (!current()) return {};
    String key(slide);
    if (!key.initialize(name) || !current()) return {};
    const auto lookup = map == Map::ThirdParty ? 0x1001268f8ULL : 0x10012649cULL;
    const auto missing = map == Map::ThirdParty ? 0x11d8a4b28ULL : 0x11d8a4af0ULL;
    using Lookup = const void *(*)(void *, const void *);
    const auto borrowed = reinterpret_cast<std::uintptr_t>(reinterpret_cast<Lookup>(slide+lookup)(
        reinterpret_cast<void *>(metadata), key.data()));
    if (!borrowed || !current()) return {};
    Value value;
    value.present = borrowed != slide+missing;
    using NativeClipIdentity::read;
    std::uintptr_t data = 0, afterData = 0;
    qint32 length = 0, afterLength = 0;
    if (!read(reader, borrowed, 0, data) || !read(reader, borrowed, 0x2c, length) ||
        length < 0 || length > limit || (length && !data)) return {};
    value.bytes.resize(length);
    for (int at = 0; at < length; at += 256) {
        if (std::uintptr_t(at) > std::numeric_limits<std::uintptr_t>::max()-data ||
            !reader(data+std::uintptr_t(at), value.bytes.data()+at, std::size_t(qMin(256, length-at)))) return {};
    }
    if (!current() || !read(reader, borrowed, 0, afterData) || afterData != data ||
        !read(reader, borrowed, 0x2c, afterLength) || afterLength != length ||
        (!value.present && length)) return {};
    value.valid = true;
    return value;
}

inline bool replace(std::uintptr_t slide, std::uintptr_t metadata, const char *name,
                    int limit, const NativeClipIdentity::Reader &reader,
                    const std::function<bool()> &current,
                    const Value &expected, const Value &next, Map map = Map::ClipFields) {
    const auto readValue = [&] { return get(slide, metadata, name, limit, reader, current, map); };
    if (!next.valid || next.bytes.size() > limit || next.bytes.contains('\0') ||
        (!next.present && !next.bytes.isEmpty()) || !(readValue() == expected)) return false;
    if (next == expected) return true;
    String key(slide);
    if (!key.initialize(name) || !current()) return false;
    if (next.present) {
        String bytes(slide);
        if (!bytes.initialize(next.bytes) || !current()) return false;
        using Writer = void (*)(void *, const void *, const void *);
        // The third-party setter is the one called by UiMpUpdateThirdPartyMetadataAction.
        const auto writer = map == Map::ThirdParty ? 0x1001269e8ULL : 0x10012658cULL;
        reinterpret_cast<Writer>(slide + writer)(
            reinterpret_cast<void *>(metadata), key.data(), bytes.data());
    } else {
        using MapGetter = void *(*)(void *);
        const auto getter = map == Map::ThirdParty ? 0x1001268b0ULL : 0x100126394ULL;
        const auto offset = map == Map::ThirdParty ? 0x30 : 0x8;
        const auto nativeMap = reinterpret_cast<std::uintptr_t>(
            reinterpret_cast<MapGetter>(slide + getter)(reinterpret_cast<void *>(metadata)));
        if (nativeMap != metadata + offset || !current()) return false;
        using Erase = std::uint64_t (*)(void *, const void *);
        if (reinterpret_cast<Erase>(slide + 0x100e73360ULL)(
                reinterpret_cast<void *>(nativeMap + 8), key.data()) != 1 || !current()) return false;
        reinterpret_cast<void (*)(void *)>(slide + 0x1001260bcULL)(reinterpret_cast<void *>(metadata));
    }
    return readValue() == next;
}

} // namespace Unbound::MacNativeColorMetadata
