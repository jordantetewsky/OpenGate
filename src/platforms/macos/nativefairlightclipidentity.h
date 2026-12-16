// SPDX-License-Identifier: MIT
#pragma once
#include "nativeclipcolorrecord.h"
#include "nativeimageverification.h"
#include <QApplication>
#include <QPointer>
#include <QScopeGuard>
#include <QSet>
#include <QThread>
#include <QWidget>
#include <optional>
#include <vector>

namespace Unbound::MacNativeFairlightClipIdentity {
// Keep the native weak handle retained for the duration of the document access.
template<class Read>
inline bool withDocumentClip(const void *clip, const std::function<bool()> &current, Read read) {
    if (!clip || !qApp || QThread::currentThread() != qApp->thread() || !current ||
        !current() || !MacNativeImageVerification::supportedFairlightImage().valid) return false;
    const auto &resolve = MacNativeImageVerification::supportedImage();
    if (!resolve.valid) return false;
    using MacNativeImageVerification::copyMemory;
    struct WeakHandle {
        std::uintptr_t value;
        ~WeakHandle() {}
    };
    using Lookup = WeakHandle (*)(const void *);
    using Release = void (*)(void *);
    const auto lookup = reinterpret_cast<Lookup>(resolve.slide + 0x100c08dc0ULL);
    const auto release = reinterpret_cast<Release>(resolve.slide + 0x1049483c4ULL);
    auto weak = lookup(clip);
    const auto retained = qScopeGuard([&] { release(&weak); });
    const auto snapshot = NativeClipIdentity::inspectHandle(copyMemory, weak.value, resolve.slide, current, false);
    if (!snapshot.valid) return false;
    const MacClipColor::Target target{reinterpret_cast<QObject *>(snapshot.model),
        QString::fromStdString(snapshot.id), weak.value, resolve.slide};
    return target.current() && read(target);
}

// Use the same Fairlight selection and document lookup as Timeline.GetSelectedClips.
// Both binaries are verified before entering this version-specific native ABI.
inline std::optional<QVector<MacClipColor::Target>> selectedClips(const QPointer<QWidget> &page) {
    const auto current = [&page] {
        return page && page->isVisible() && page->objectName() == "WStackPage_Audio";
    };
    if (!qApp || QThread::currentThread() != qApp->thread() || !current()) return {};
    const auto &resolve = MacNativeImageVerification::supportedImage();
    if (!resolve.valid) return {};
    const auto fairlight = MacNativeImageVerification::supportedFairlightImage();
    if (!fairlight.valid) return {};
    using MacNativeImageVerification::copyMemory;
    constexpr std::uintptr_t interfaceAddress = 0x1e4dac0;
    constexpr std::uintptr_t interfaceVtable = 0x1b87bd8;
    constexpr std::uintptr_t selectionSlot = 0xa8;
    constexpr std::uintptr_t selectionAddress = 0x2a94b8;
    constexpr std::uintptr_t interfaceLink = 0x11df75ab0ULL;
    const auto interface = fairlight.slide + interfaceAddress;
    std::uintptr_t active = 0, vtable = 0, selection = 0;
    if (!copyMemory(resolve.slide + interfaceLink, &active, sizeof(active)) || active != interface ||
        !copyMemory(interface, &vtable, sizeof(vtable)) || vtable != fairlight.slide + interfaceVtable ||
        !copyMemory(vtable + selectionSlot, &selection, sizeof(selection)) ||
        selection != fairlight.slide + selectionAddress) return {};

    using FairlightClips = std::vector<void *>;
    using ReadSelection = FairlightClips (*)(const void *, int, bool);
    const auto clips = reinterpret_cast<ReadSelection>(selection)(reinterpret_cast<const void *>(interface), 2, false);
    if (!current() || clips.size() > 256) return {};

    QVector<MacClipColor::Target> targets;
    QSet<QString> seen;
    for (const auto clip : clips) {
        if (!withDocumentClip(clip, current, [&](const auto &target) {
                if (seen.contains(target.id)) return false;
                seen.insert(target.id);
                targets.append(target);
                return true;
            })) return {};
    }
    return current() ? std::optional<QVector<MacClipColor::Target>>(targets) : std::nullopt;
}
} // namespace Unbound::MacNativeFairlightClipIdentity
