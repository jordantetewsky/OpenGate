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
inline bool withDocumentClip(const void *clip, const std::function<bool()> &current, Read read,
                             const char **failure = nullptr) {
    const auto fail = [failure](const char *reason) {
        if (failure) *failure = reason;
        return false;
    };
    if (!clip || !qApp || QThread::currentThread() != qApp->thread() || !current ||
        !current() || !MacNativeImageVerification::supportedFairlightImage().valid) return fail("inactive-draw-context");
    const auto &resolve = MacNativeImageVerification::supportedImage();
    if (!resolve.valid) return fail("unsupported-resolve-image");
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
    if (!weak.value) return fail("unregistered-fairlight-clip");
    const auto snapshot = NativeClipIdentity::inspectHandle(copyMemory, weak.value, resolve.slide, current, false);
    if (!snapshot.valid) return fail(snapshot.status);
    const MacClipColor::Target target{reinterpret_cast<QObject *>(snapshot.model),
        QString::fromStdString(snapshot.id), weak.value, resolve.slide};
    if (!target.current()) return fail("document-target-expired");
    return read(target);
}

// The native selection enumerator uses the link at VClip+0x188 as its
// document-lookup key. Render entries carry the VClip itself.
inline const void *renderDocumentKey(const void *clip) {
    if (!clip) return nullptr;
    // The verified EditList draw supplies the VClip base pointer. Its table
    // can belong to a subclass in another library. Resolve's document index
    // compares the key by value, then withDocumentClip validates the owner.
    std::uintptr_t link = 0;
    if (!MacNativeImageVerification::copyMemory(std::uintptr_t(clip) + 0x188, &link, sizeof(link)))
        return nullptr;
    return reinterpret_cast<const void *>(link);
}

// Resolve's EditList draw follows this reference for its wrapped clips. The
// other two references are channel views and can have independent paint.
inline const void *renderSourceClip(const void *clip) {
    const auto image = MacNativeImageVerification::supportedFairlightImage();
    if (!clip || !image.valid) return nullptr;
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t table = 0, type = 0, source = 0, related = 0;
    if (!copyMemory(std::uintptr_t(clip), &table, sizeof(table)) ||
        table < image.slide + 0x1b5de70 || table >= image.slide + 0x1c986e8 ||
        !copyMemory(table + 0x4f0, &type, sizeof(type)) ||
        !copyMemory(table + 0x6b0, &source, sizeof(source))) return nullptr;
    const auto nativeCode = [image](std::uintptr_t function) {
        return function >= image.slide + 0x83d8 && function < image.slide + 0x105d208;
    };
    if (!nativeCode(type) || !nativeCode(source) ||
        reinterpret_cast<int (*)(const void *)>(type)(clip) != 4) return nullptr;
    const auto reference = reinterpret_cast<std::uintptr_t (*)(const void *)>(source)(clip);
    if (!copyMemory(reference, &related, sizeof(related)) || related == std::uintptr_t(clip)) return nullptr;
    return reinterpret_cast<const void *>(related);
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
