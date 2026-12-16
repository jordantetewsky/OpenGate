// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QApplication>
#include <QPointer>
#include <QThread>

namespace Unbound::MacNativeActiveTimeline {
using MacNativeImageVerification::copyMemory;

inline std::uintptr_t pointerAt(std::uintptr_t address) {
    std::uintptr_t value = 0;
    return address && copyMemory(address, &value, sizeof(value)) ? value : 0;
}

inline std::uintptr_t weakTarget(std::uintptr_t handle) {
    quint8 flags = 1;
    return handle && copyMemory(handle + 0x20, &flags, sizeof(flags)) && !(flags & 1)
        ? pointerAt(handle) : 0;
}

// Resolve's active timeline controller is shared by its pages. Follow the same
// document sequence as the native Fairlight Change Track Color command.
inline QPointer<QObject> sequence() {
    if (!qApp || QThread::currentThread() != qApp->thread()) return {};
    const auto &image = MacNativeImageVerification::supportedImage();
    if (!image.valid) return {};
    const auto state = pointerAt(image.slide + 0x11d2b3088ULL);
    const auto service = state ? pointerAt(state + 8) : 0;
    if (!service || pointerAt(service) != image.slide + 0x11d4d8650ULL) return {};
    const auto controller = pointerAt(service + 0x48);
    if (!controller) return {};
    const auto timeline = weakTarget(pointerAt(controller + 0x28));
    if (timeline && pointerAt(timeline) != image.slide + 0x11d2da0c8ULL) return {};
    const auto address = timeline ? weakTarget(pointerAt(timeline + 0x118))
                                  : weakTarget(pointerAt(controller + 0x30));
    if (!address || pointerAt(address) != image.slide + MacNativeImageVerification::documentSequenceVtable)
        return {};
    return reinterpret_cast<QObject *>(address);
}

inline QPointer<QObject> audioTrack(const QPointer<QObject> &sequenceObject, int index) {
    const auto &image = MacNativeImageVerification::supportedImage();
    if (!image.valid || index < 0 || !sequenceObject) return {};
    const auto address = std::uintptr_t(sequenceObject.data());
    const auto collection = weakTarget(pointerAt(address + 0x470));
    if (!collection || pointerAt(collection) != image.slide + 0x11d2d73c8ULL) return {};
    struct Range { std::uintptr_t begin, end; } range{};
    if (!copyMemory(collection + 0x120, &range, sizeof(range)) || !range.begin ||
        range.end < range.begin || (range.end - range.begin) % sizeof(std::uintptr_t) ||
        std::size_t(index) >= (range.end - range.begin) / sizeof(std::uintptr_t)) return {};
    const auto track = weakTarget(pointerAt(range.begin + std::size_t(index) * sizeof(std::uintptr_t)));
    if (!track || pointerAt(track) != image.slide + MacNativeImageVerification::documentTrackVtable ||
        weakTarget(pointerAt(track + 0x158)) != address) return {};
    return reinterpret_cast<QObject *>(track);
}
} // namespace Unbound::MacNativeActiveTimeline
