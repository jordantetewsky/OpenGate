// SPDX-License-Identifier: MIT
#pragma once
#include "nativemetadatamap.h"
#include "nativebtstring.h"
#include "nativetimelineidentity.h"

namespace Unbound::WindowsNativeClipColorRecord {
inline constexpr char key[] = "com.cinewaltz.opengate.clip-paint.v1";
inline constexpr int maximumBytes = 4096;

struct Target {
    QPointer<QObject> model;
    QString id;
    quintptr weak = 0;

    bool current() const {
        using namespace WindowsNativeEditTrackIdentity;
        quintptr owner = 0;
        quint8 flags = 1;
        return model && qApp && QThread::currentThread() == qApp->thread() &&
            read(weak, 0x20, flags) && !flags && read(weak, 0, owner) && owner == quintptr(model.data()) &&
            databaseUuid(owner) == id;
    }

    quintptr blob() const { return current() ? WindowsNativeTimelineIdentity::linked(quintptr(model.data()), 0x430) : 0; }

    bool missing() const {
        quintptr handle = 1;
        return current() && WindowsNativeEditTrackIdentity::read(quintptr(model.data()), 0x430, handle) && !handle;
    }
};

inline std::optional<Target> targetForHandle(quintptr handle) {
    using namespace WindowsNativeEditTrackIdentity;
    const auto image = supportedImageBase();
    quintptr model = 0, table = 0;
    quint8 flags = 1;
    if (!image || !qApp || QThread::currentThread() != qApp->thread() ||
        !read(handle, 0x20, flags) || flags || !read(handle, 0, model) || !read(model, 0, table) ||
        (table != image + 0x8980df8 && table != image + 0x8995870 && table != image + 0x8983a58)) return {};
    const auto id = databaseUuid(model);
    if (id.isEmpty()) return {};
    Target result{reinterpret_cast<QObject *>(model), id, handle};
    return result.current() ? std::optional<Target>{result} : std::nullopt;
}

inline std::optional<Target> capture(QGraphicsObject *container) {
    using namespace WindowsNativeEditTrackIdentity;
    const auto image = supportedImageBase();
    if (!image || !container || !qApp || QThread::currentThread() != qApp->thread()) return {};
    auto pending = container->childItems();
    if (pending.size() > 64) return {};
    QPointer<QGraphicsObject> graphics;
    std::optional<Target> found;
    quintptr handle = 0, table = 0;
    for (int visits = 0; !pending.isEmpty() && visits < 64; ++visits) {
        auto item = pending.takeFirst();
        auto object = item->toGraphicsObject();
        if (object && read(quintptr(object), 0, table) &&
            (table == image + 0x7cd6cf0 || table == image + 0x7cdc268 || table == image + 0x7cd9220)) {
            if (!read(quintptr(object), 0xc0, handle)) return {};
            const auto next = targetForHandle(handle);
            if (!next || (found && found->model != next->model)) return {};
            found = next;
            graphics = object;
        }
        const auto children = item->childItems();
        if (pending.size() + children.size() > 64) return {};
        pending.append(children);
    }
    quintptr last = 0;
    if (!pending.isEmpty() || !found || !graphics || !read(quintptr(graphics.data()), 0xc0, last) ||
        last != found->weak || !found->current()) return {};
    return found;
}

struct Value {
    QByteArray bytes;
    QString nativeColor;
};

inline quintptr metadata(const Target &target, quintptr blob) {
    using namespace WindowsNativeEditTrackIdentity;
    const auto image = supportedImageBase();
    quintptr table = 0;
    if (!image || !target.current() || !read(blob, 0, table) || table != image + 0x8917f08 ||
        !read(blob, 0x198, table) || table != image + 0x8901140 || target.blob() != blob) return 0;
    return blob + 0x198;
}

inline std::optional<Value> read(const Target &target) {
    using WindowsNativeEditTrackIdentity::read;
    const auto blob = target.blob();
    const auto fields = metadata(target, blob);
    if (!fields) return {};
    const auto record = WindowsNativeMetadataMap::lookup(fields, 0x10, key, maximumBytes);
    if (!record) return {};

    quintptr text = 0;
    qint32 length = 0;
    qint64 offset = 0;
    ushort color[64]{};
    if (!read(blob, 0x270, text) || !read(text, 4, length) || length < 0 || length > 64 ||
        !read(text, 16, offset) || offset < 24 || offset > 4096) return {};
    SIZE_T copied = 0;
    const auto bytes = size_t(length) * sizeof(ushort);
    if ((length && (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(text + quintptr(offset)),
                                        color, bytes, &copied) || copied != bytes)) || target.blob() != blob) return {};
    return Value{*record, QString::fromUtf16(color, length)};
}

inline bool replace(const Target &target, const QByteArray &expected, const QByteArray &bytes) {
    const auto current = read(target);
    if (!current || current->bytes != expected || bytes.contains('\0') || bytes.size() > maximumBytes) return false;
    if (expected == bytes) return true;
    const auto fields = metadata(target, target.blob());
    if (!fields) return false;
    WindowsNativeMetadataMap::NativeString name{std::string(key)}, content{bytes.toStdString()};
    using SetField = void (*)(quintptr, const void *, const void *);
    const auto image = WindowsNativeEditTrackIdentity::supportedImageBase();
    reinterpret_cast<SetField>(image + 0x57a7100)(fields, &name, &content);
    const auto after = read(target);
    return after && after->bytes == bytes;
}

} // namespace Unbound::WindowsNativeClipColorRecord
