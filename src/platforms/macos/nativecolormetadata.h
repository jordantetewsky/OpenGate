// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipidentitysnapshot.h"
#include <QByteArray>
#include <cstring>

namespace Unbound::MacNativeColorMetadata {

// Access one OpenGate key in the BtMetadata map of a verified native owner.
struct Value { bool valid = false, present = false; QByteArray bytes; };
enum class Map { ClipFields, ThirdParty };
struct Functions {
    std::uintptr_t slide, construct, destroy, lookup, missing, writer, mapGetter, erase, notify;
    std::size_t mapOffset;
};

inline Functions baseline(std::uintptr_t slide, Map map) {
    const bool thirdParty = map == Map::ThirdParty;
    return {slide, 0x100158a38ULL, 0x100158c50ULL,
            thirdParty ? 0x1001268f8ULL : 0x10012649cULL,
            thirdParty ? 0x11d8a4b28ULL : 0x11d8a4af0ULL,
            thirdParty ? 0x1001269e8ULL : 0x10012658cULL,
            thirdParty ? 0x1001268b0ULL : 0x100126394ULL,
            0x100e73360ULL, 0x1001260bcULL, thirdParty ? std::size_t(0x30) : std::size_t(0x8)};
}
inline bool operator==(const Value &a, const Value &b) {
    return a.valid && b.valid && a.present == b.present && a.bytes == b.bytes;
}

// The lane document uses the ThirdParty tree observed on all supported
// document layouts. The key comparator orders strings by length, then bytes.
inline Value readLaneRecord(std::uintptr_t metadata, const QByteArray &key, int limit,
                            const NativeClipIdentity::Reader &reader,
                            const std::function<bool()> &current) {
    if (!current()) return {};
    using NativeClipIdentity::read;
    std::uintptr_t node = 0;
    if (!read(reader, metadata, 0x40, node)) return {};
    for (int depth = 0; node && depth < 128; ++depth) {
        qint32 length = 0;
        if (!read(reader, node, 0x4c, length) || length < 0) return {};
        int order = length - key.size();
        if (!order) {
            std::uintptr_t data = 0;
            QByteArray candidate(length, Qt::Uninitialized);
            if (!read(reader, node, 0x20, data) ||
                (length && !reader(data, candidate.data(), std::size_t(length)))) return {};
            order = std::memcmp(candidate.constData(), key.constData(), std::size_t(length));
        }
        if (order) {
            if (!read(reader, node, order < 0 ? 8 : 0, node)) return {};
            continue;
        }
        std::uintptr_t data = 0;
        if (!read(reader, node, 0x58, data) || !read(reader, node, 0x84, length) ||
            length < 0 || length > limit || (length && !data)) return {};
        QByteArray value(length, Qt::Uninitialized);
        for (int at = 0; at < length; at += 256) {
            if (std::uintptr_t(at) > std::numeric_limits<std::uintptr_t>::max() - data ||
                !reader(data + std::uintptr_t(at), value.data() + at,
                        std::size_t(qMin(256, length - at)))) return {};
        }
        std::uintptr_t finalData = 0;
        qint32 finalLength = 0;
        if (!current() || !read(reader, node, 0x58, finalData) || finalData != data ||
            !read(reader, node, 0x84, finalLength) || finalLength != length) return {};
        return {true, true, std::move(value)};
    }
    return !node && current() ? Value{true, false, {}} : Value{};
}

// One bounded native BtString temporary. Allocation/constructor/destructor ABI
// comes from the retained exact-image canonical carrier, not a Qt shadow field.
class String {
  public:
    explicit String(const Functions &functions) : functions(functions) {}
    bool initialize(const QByteArray &bytes) {
        if (initialized) return false;
        using Constructor = void *(*)(void *, const char *, int, bool);
        const auto result = reinterpret_cast<Constructor>(functions.slide + functions.construct)(
            storage, bytes.constData(), bytes.size(), false);
        initialized = true;
        return result == storage;
    }
    ~String() {
        if (initialized) reinterpret_cast<void (*)(void *)>(functions.slide + functions.destroy)(storage);
    }
    const void *data() const { return storage; }
  private:
    Q_DISABLE_COPY(String)
    Functions functions;
    alignas(16) unsigned char storage[56]{};
    bool initialized = false;
};

inline Value get(const Functions &functions, std::uintptr_t metadata, const char *name,
                 int limit, const NativeClipIdentity::Reader &reader,
                 const std::function<bool()> &current) {
    if (!current()) return {};
    String key(functions);
    if (!key.initialize(name) || !current()) return {};
    using Lookup = const void *(*)(void *, const void *);
    const auto borrowed = reinterpret_cast<std::uintptr_t>(reinterpret_cast<Lookup>(functions.slide + functions.lookup)(
        reinterpret_cast<void *>(metadata), key.data()));
    if (!borrowed || !current()) return {};
    Value value;
    value.present = borrowed != functions.slide + functions.missing;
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

inline Value get(std::uintptr_t slide, std::uintptr_t metadata, const char *name,
                 int limit, const NativeClipIdentity::Reader &reader,
                 const std::function<bool()> &current, Map map = Map::ClipFields) {
    return get(baseline(slide, map), metadata, name, limit, reader, current);
}

inline bool replace(const Functions &functions, std::uintptr_t metadata, const char *name,
                    int limit, const NativeClipIdentity::Reader &reader,
                    const std::function<bool()> &current,
                    const Value &expected, const Value &next) {
    const auto readValue = [&] { return get(functions, metadata, name, limit, reader, current); };
    if (!next.valid || next.bytes.size() > limit || next.bytes.contains('\0') ||
        (!next.present && !next.bytes.isEmpty()) || !(readValue() == expected)) return false;
    if (next == expected) return true;
    String key(functions);
    if (!key.initialize(name) || !current()) return false;
    if (next.present) {
        String bytes(functions);
        if (!bytes.initialize(next.bytes) || !current()) return false;
        using Writer = void (*)(void *, const void *, const void *);
        // The third-party setter is the one called by UiMpUpdateThirdPartyMetadataAction.
        reinterpret_cast<Writer>(functions.slide + functions.writer)(
            reinterpret_cast<void *>(metadata), key.data(), bytes.data());
    } else {
        using MapGetter = void *(*)(void *);
        const auto nativeMap = reinterpret_cast<std::uintptr_t>(
            reinterpret_cast<MapGetter>(functions.slide + functions.mapGetter)(reinterpret_cast<void *>(metadata)));
        if (nativeMap != metadata + functions.mapOffset || !current()) return false;
        using Erase = std::uint64_t (*)(void *, const void *);
        if (reinterpret_cast<Erase>(functions.slide + functions.erase)(
                reinterpret_cast<void *>(nativeMap + 8), key.data()) != 1 || !current()) return false;
        reinterpret_cast<void (*)(void *)>(functions.slide + functions.notify)(reinterpret_cast<void *>(metadata));
    }
    return readValue() == next;
}

inline bool replace(std::uintptr_t slide, std::uintptr_t metadata, const char *name,
                    int limit, const NativeClipIdentity::Reader &reader,
                    const std::function<bool()> &current, const Value &expected, const Value &next,
                    Map map = Map::ClipFields) {
    return replace(baseline(slide, map), metadata, name, limit, reader, current, expected, next);
}

} // namespace Unbound::MacNativeColorMetadata
