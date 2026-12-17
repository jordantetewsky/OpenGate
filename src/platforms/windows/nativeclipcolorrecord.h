// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/clipcolorassignment.h"
#include "nativemetadatamap.h"
#include "nativetimelineidentity.h"

namespace Unbound::WindowsNativeClipColorRecord {
// A copied assignment belongs to the clip instance, never the Media Pool
// source. Read the same payload that the Mac adapter leaves in a native DRP.
inline std::optional<ColorPreset> swatch(QGraphicsObject *container) {
    using namespace WindowsNativeEditTrackIdentity;
    using WindowsNativeTimelineIdentity::linked;
    const auto image = supportedImageBase();
    if (!image || !container || !qApp || QThread::currentThread() != qApp->thread()) return {};
    auto pending = container->childItems();
    if (pending.size() > 64) return {};
    QPointer<QGraphicsObject> graphics;
    quintptr model = 0, table = 0;
    for (int visits = 0; !pending.isEmpty() && visits < 64; ++visits) {
        auto item = pending.takeFirst();
        auto object = item->toGraphicsObject();
        if (object && read(quintptr(object), 0, table) &&
            (table == image + 0x7cd6cf0 || table == image + 0x7cdc268 || table == image + 0x7cd9220)) {
            const auto next = linked(quintptr(object), 0xc0);
            if (!read(next, 0, table) ||
                (table != image + 0x8980df8 && table != image + 0x8995870 && table != image + 0x8983a58) ||
                (model && model != next)) return {};
            model = next;
            graphics = object;
        }
        const auto children = item->childItems();
        if (pending.size() + children.size() > 64) return {};
        pending.append(children);
    }
    if (!pending.isEmpty() || !graphics || !model || linked(quintptr(graphics.data()), 0xc0) != model) return {};
    const auto blob = linked(model, 0x430);
    const auto metadata = blob + 0x198;
    if (!read(blob, 0, table) || table != image + 0x8917f08 ||
        !read(metadata, 0, table) || table != image + 0x8901140) return {};
    const auto record = WindowsNativeMetadataMap::lookup(metadata, 0x10, "com.cinewaltz.opengate.clip-paint.v1", 4096);
    if (!record || record->isEmpty()) return {};

    // The native fallback prevents an old assignment from covering up a
    // subsequent stock color change made on another machine.
    quintptr text = 0;
    qint32 length = 0;
    qint64 offset = 0;
    ushort color[64]{};
    if (!read(blob, 0x270, text) || !read(text, 4, length) || length < 1 || length > 64 ||
        !read(text, 16, offset) || offset < 24 || offset > 4096) return {};
    SIZE_T copied = 0;
    const auto bytes = size_t(length) * sizeof(ushort);
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(text + quintptr(offset)),
                           color, bytes, &copied) || copied != bytes ||
        !graphics || linked(quintptr(graphics.data()), 0xc0) != model || linked(model, 0x430) != blob) return {};
    const auto decoded = ClipColorAssignment::decode(*record);
    if (!decoded || !decoded->paint.opaque() || !decoded->matchesNative(QString::fromUtf16(color, length))) return {};
    return decoded->paint;
}
} // namespace Unbound::WindowsNativeClipColorRecord
