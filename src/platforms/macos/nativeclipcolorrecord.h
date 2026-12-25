// SPDX-License-Identifier: MIT
#pragma once
#include "timelineclipidentityprobe.h"
#include "nativeclipcolorprofile.h"
#include <QGraphicsObject>
#include <QMetaType>
#include <QPointer>
#include <optional>

namespace Unbound::MacClipColor {
inline constexpr char assignmentKey[] = "com.cinewaltz.opengate.clip-paint.v1";
using MacNativeColorMetadata::String;
using MacNativeColorMetadata::Value;
// Captured model identity is independent of the originating view and SDK proxy.
// QPointer is checked before reading its native weak handle on the GUI thread.
struct Target {
    QPointer<QObject> model;
    QString id;
    std::uintptr_t weak = 0, slide = 0;
    bool current() const {
        if (!qApp || QThread::currentThread() != qApp->thread() || !model ||
            !profile() || slide != profile()->history.slide) return false;
        using NativeClipIdentity::read;
        const NativeClipIdentity::Reader reader = MacTimelineClipIdentity::copyMemory;
        std::uintptr_t owner = 0, data = 0;
        quint8 flags = 1;
        qint32 count = 0;
        qint64 offset = 0;
        if (!read(reader, weak, 0, owner) || owner != std::uintptr_t(model.data()) ||
            !read(reader, weak, 0x20, flags) || (flags & 1) ||
            !read(reader, owner, 0x18, data) || !read(reader, data, 4, count) ||
            !read(reader, data, 16, offset) || count < 1 || count > 128 || offset < 24 || offset > 4096)
            return false;
        char16_t characters[128]{};
        if (std::uintptr_t(offset) > std::numeric_limits<std::uintptr_t>::max()-data) return false;
        return reader(data + std::uintptr_t(offset), characters, std::size_t(count)*2) &&
            QString::fromUtf16(reinterpret_cast<const ushort *>(characters), count) == id;
    }
    static std::optional<Target> capture(QGraphicsObject *container, QString *reason = nullptr) {
        if (reason) *reason = "unsupported-native-clip-class";
        if (!container || !qApp || QThread::currentThread() != qApp->thread()) return {};
        const auto &binding = profile();
        if (!binding) {
            if (reason) *reason = "unsupported-clip-color-image";
            return {};
        }
        auto pending = container->childItems();
        std::optional<Target> found;
        int visits = 0;
        while (!pending.isEmpty() && ++visits <= 64) {
            auto item = pending.takeFirst();
            auto object = dynamic_cast<QObject *>(item);
            if (object && MacTimelineClipIdentity::isSupportedUiObject(object)) {
                QPointer<QObject> alive = object;
                int reads = 0;
                const NativeClipIdentity::Reader reader = [&reads](auto p, auto out, auto n) {
                    return ++reads <= 64 && n <= 256 && MacTimelineClipIdentity::copyMemory(p, out, n);
                };
                const auto snapshot = NativeClipIdentity::inspect(reader, std::uintptr_t(object),
                    binding->history.slide, [&alive] { return bool(alive); }, false, binding->identity);
                if (!snapshot.valid) {
                    if (reason) *reason = snapshot.status;
                    return {};
                }
                Target next;
                next.model = reinterpret_cast<QObject *>(snapshot.model);
                next.id = QString::fromStdString(snapshot.id);
                next.slide = binding->history.slide;
                if (!MacTimelineClipIdentity::copyMemory(std::uintptr_t(object)+0xc0, &next.weak, 8) ||
                    !next.current() || (found && found->model != next.model)) {
                    if (reason) *reason = "native-clip-owner-changed-or-ambiguous";
                    return {};
                }
                found = next;
            }
            for (auto child : item->childItems()) {
                if (pending.size() >= 64) return {};
                pending.append(child);
            }
        }
        return pending.isEmpty() ? found : std::optional<Target>{};
    }
};

// Read/compare/write only OpenGate's fixed key. Foreign native metadata stays in
// its existing map and is neither decoded nor replaced by this adapter.
class Record {
  public:
    explicit Record(const Target &target) : target(target) {}
    bool backingMissing() const {
        std::uintptr_t handle = 0;
        return target.current() &&
            NativeClipIdentity::read(reader, std::uintptr_t(target.model.data()), 0x440, handle) &&
            !handle && target.current();
    }
    bool open() {
        if (!target.current() || QMetaType::type("BtString") == QMetaType::UnknownType ||
            QMetaType::sizeOf(QMetaType::type("BtString")) != 56) return false;
        using NativeClipIdentity::read;
        quint8 flags = 1;
        std::uintptr_t vtable = 0;
        if (!read(reader, std::uintptr_t(target.model.data()), 0x440, weak) ||
            !read(reader, weak, 0x20, flags) || (flags & 1) || !read(reader, weak, 0, blob) ||
            !read(reader, blob, 0, vtable) || vtable != target.slide + profile()->blobTable ||
            !read(reader, blob, 0x258, vtable) || vtable != target.slide + profile()->metadataTable) return false;
        metadata = blob+0x258;
        return current();
    }
    QString nativeColor() const {
        if (!current()) return {};
        using NativeClipIdentity::read;
        std::uintptr_t data = 0;
        qint32 length = 0;
        qint64 offset = 0;
        if (!read(reader, blob, 0x3f8, data) || !read(reader, data, 4, length) ||
            !read(reader, data, 16, offset) || length < 0 || length > 64 || offset < 24 || offset > 4096) return {};
        char16_t characters[64]{};
        if (std::uintptr_t(offset) > std::numeric_limits<std::uintptr_t>::max()-data) return {};
        if (length && !reader(data+std::uintptr_t(offset), characters, std::size_t(length)*2)) return {};
        return current() ? QString::fromUtf16(reinterpret_cast<const ushort *>(characters), length) : QString();
    }
    Value get() const {
        return MacNativeColorMetadata::get(profile()->fields, metadata, assignmentKey, 4096, reader,
                                           [this] { return current(); });
    }
    bool assign(const Value &next, const Value &expected) {
        return MacNativeColorMetadata::replace(profile()->fields, metadata, assignmentKey, 4096, reader,
                                               [this] { return current(); }, expected, next);
    }
  private:
    const Target &target;
    std::uintptr_t weak = 0, blob = 0, metadata = 0;
    mutable int reads = 0;
    const NativeClipIdentity::Reader reader = [this](auto p, auto out, auto n) {
        return ++reads <= 384 && n <= 256 && MacTimelineClipIdentity::copyMemory(p, out, n);
    };
    bool current() const {
        using NativeClipIdentity::read;
        std::uintptr_t nowWeak = 0, nowBlob = 0;
        quint8 flags = 1;
        return target.current() && read(reader, std::uintptr_t(target.model.data()), 0x440, nowWeak) &&
            nowWeak == weak && read(reader, weak, 0x20, flags) && !(flags & 1) &&
            read(reader, weak, 0, nowBlob) && nowBlob == blob;
    }
};
} // namespace Unbound::MacClipColor
