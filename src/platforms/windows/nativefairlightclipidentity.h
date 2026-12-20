// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorrecord.h"
#include "nativefairlightrows.h"
#include <QScopeGuard>
#include <memory>
#include <vector>

namespace Unbound::WindowsNativeFairlightClipIdentity {
using WindowsNativeClipColorRecord::Target;
using WindowsNativeEditTrackIdentity::read;

inline std::optional<Target> documentClip(const void *key) {
    const auto image = WindowsNativeEditTrackIdentity::supportedImageBase();
    if (!key || !image || !qApp || QThread::currentThread() != qApp->thread()) return {};
    using Lookup = void *(*)(quintptr *, const void *);
    using Release = void (*)(quintptr, quint64);
    quintptr handle = 0;
    reinterpret_cast<Lookup>(image + 0x40b7bb0)(&handle, key);
    if (!handle) return {};
    const auto release = qScopeGuard([&] { reinterpret_cast<Release>(image + 0xf131a0)(handle, 1); });
    return WindowsNativeClipColorRecord::targetForHandle(handle);
}

// Resolve wraps some clips for display. Follow the same source reference
// as EditList, while leaving channel views free to own their document paint.
inline const void *renderSource(quintptr image, const void *clip) {
    quintptr table = 0, type = 0, source = 0, related = 0;
    if (!image || !read(quintptr(clip), 0, table) || table < image + 0x1272000 ||
        table >= image + 0x1dc216a || !read(table, 0x4e8, type) || !read(table, 0x6a8, source)) return nullptr;
    const auto code = [image](quintptr address) {
        return address >= image + 0x1000 && address < image + 0x1271073;
    };
    if (!code(type) || !code(source) || reinterpret_cast<int (*)(const void *)>(type)(clip) != 4) return nullptr;
    const auto reference = reinterpret_cast<quintptr (*)(const void *)>(source)(clip);
    return read(reference, 0, related) && related != quintptr(clip) ? reinterpret_cast<const void *>(related) : nullptr;
}

inline std::optional<Target> linkedDocumentClip(const void *clip) {
    quintptr key = 0;
    if (read(quintptr(clip), 0x1a8, key))
        if (auto result = documentClip(reinterpret_cast<const void *>(key))) return result;
    return documentClip(clip);
}

inline std::optional<Target> renderedClip(quintptr image, const void *clip) {
    if (auto result = linkedDocumentClip(clip)) return result;
    return linkedDocumentClip(renderSource(image, clip));
}

inline std::optional<QVector<Target>> selectedClips(const QPointer<QWidget> &page) {
    if (!page || !page->isVisible() || !qApp || QThread::currentThread() != qApp->thread() ||
        !WindowsNativeEditTrackIdentity::supportedImageBase()) return {};
    const auto image = WindowsNativeFairlightRows::imageBase();
    const auto interfaceObject = image + 0x1ec3890;
    quintptr table = 0, method = 0;
    if (!image || !read(interfaceObject, 0, table) || table != image + 0x12c7980 ||
        !read(table, 0xa0, method) || method != image + 0x2bb510) return {};

    using Keys = std::vector<const void *>;
    using Select = void *(*)(void *, void *, int, bool);
    alignas(Keys) std::byte storage[sizeof(Keys)]{};
    reinterpret_cast<Select>(method)(reinterpret_cast<void *>(interfaceObject), storage, 2, false);
    const auto keys = std::launder(reinterpret_cast<Keys *>(storage));
    const auto destroy = qScopeGuard([&] { std::destroy_at(keys); });
    if (!page || !page->isVisible() || keys->size() > 256) return {};

    QVector<Target> result;
    QSet<QString> seen;
    for (const auto key : *keys) {
        const auto target = documentClip(key);
        if (!target || seen.contains(target->id)) return {};
        seen.insert(target->id);
        result.append(*target);
    }
    return result;
}
} // namespace Unbound::WindowsNativeFairlightClipIdentity
