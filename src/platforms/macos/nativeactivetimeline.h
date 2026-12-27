// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolordocumenttypes.h"
#include <QApplication>
#include <QPointer>
#include <QThread>
#include <QVector>
#include <dlfcn.h>
#include <optional>

namespace Unbound::MacNativeActiveTimeline {
using MacNativeImageVerification::copyMemory;

inline std::uintptr_t pointerAt(std::uintptr_t address) {
    std::uintptr_t value = 0;
    return address && copyMemory(address, &value, sizeof(value)) ? value : 0;
}

inline std::uintptr_t weakTarget(std::uintptr_t handle, quint8 expiredMask = 1) {
    quint8 flags = 1;
    return handle && copyMemory(handle + 0x20, &flags, sizeof(flags)) && !(flags & expiredMask)
        ? pointerAt(handle) : 0;
}

// Resolve's active timeline controller is shared by its pages. Follow the same
// document sequence as the native Fairlight Change Track Color command.
inline std::uintptr_t sequenceHandle(const MacNativeColorDocumentTypes::Types &types) {
    if (!qApp || QThread::currentThread() != qApp->thread()) return 0;
    static const auto exportedState = std::uintptr_t(dlsym(RTLD_MAIN_ONLY,
        "_ZZN11BtSingletonI9UiServiceE8GetStateEvE7s_State"));
    const auto state = types.serviceState ? types.slide + types.serviceState : exportedState;
    const auto service = state ? pointerAt(state + 8) : 0;
    if (!service || pointerAt(service) != types.slide + types.serviceVtable) return 0;
    const auto controller = pointerAt(service + 0x48);
    if (!controller) return 0;
    const auto timeline = weakTarget(pointerAt(controller + 0x28), types.expiredMask);
    if (timeline && pointerAt(timeline) != types.slide + types.timelineVtable) return 0;
    const auto handle = pointerAt(timeline ? timeline + 0x118 : controller + 0x30);
    const auto address = weakTarget(handle,types.expiredMask);
    return address && pointerAt(address)==types.slide+types.sequenceVtable ? handle : 0;
}

inline QPointer<QObject> sequence() {
    const auto types = MacNativeColorDocumentTypes::resolve();
    if (!types) return {};
    return reinterpret_cast<QObject *>(weakTarget(sequenceHandle(*types),types->expiredMask));
}

enum class TrackKind { Video, Audio, Subtitle };

inline std::uintptr_t trackCollection(const QPointer<QObject> &sequence,
                                      const MacNativeColorDocumentTypes::Types &types) {
    if (!sequence || !qApp || QThread::currentThread() != qApp->thread()) return 0;
    const auto address = std::uintptr_t(sequence.data());
    if (pointerAt(address) != types.slide + types.sequenceVtable) return 0;
    const auto collection = weakTarget(pointerAt(address + 0x470), types.expiredMask);
    return collection && pointerAt(collection) == types.slide + types.sequenceCollectionVtable
        ? collection : 0;
}

inline QPointer<QObject> documentTrack(std::uintptr_t handle, std::uintptr_t sequence,
                                      const MacNativeColorDocumentTypes::Types &types) {
    const auto track = weakTarget(handle, types.expiredMask);
    if (!track || pointerAt(track) != types.slide + types.trackVtable ||
        weakTarget(pointerAt(track + types.trackSequenceOffset), types.expiredMask) != sequence)
        return {};
    return reinterpret_cast<QObject *>(track);
}

inline std::optional<QVector<QPointer<QObject>>> tracks(const QPointer<QObject> &sequenceObject,
                                                        TrackKind kind) {
    const auto types = MacNativeColorDocumentTypes::resolve();
    const auto collection = types ? trackCollection(sequenceObject, *types) : 0;
    if (!collection) return {};
    const auto address = std::uintptr_t(sequenceObject.data());
    // Sm2SequenceContainer's VideoTrackVec, AudioTrackVec and SubtitleTrackVec.
    const std::size_t offset = 0x108 + std::size_t(kind) * 0x18;
    struct Range { std::uintptr_t begin, end; } range{};
    if (!copyMemory(collection + offset, &range, sizeof(range)) ||
        range.end < range.begin || (range.end - range.begin) % sizeof(std::uintptr_t)) return {};
    const auto count = (range.end - range.begin) / sizeof(std::uintptr_t);
    if (count > 512) return {};
    QVector<std::uintptr_t> handles(int(count), 0);
    if (count && !copyMemory(range.begin, handles.data(), count * sizeof(std::uintptr_t))) return {};
    QVector<QPointer<QObject>> result;
    result.reserve(int(count));
    for (const auto handle : handles) {
        const auto track = documentTrack(handle, address, *types);
        if (!track) return {};
        result.append(track);
    }
    return result;
}

inline QPointer<QObject> audioTrack(const QPointer<QObject> &sequenceObject, int index) {
    if (index < 0) return {};
    const auto types = MacNativeColorDocumentTypes::resolve();
    const auto collection = types ? trackCollection(sequenceObject, *types) : 0;
    if (!collection) return {};
    const auto address = std::uintptr_t(sequenceObject.data());
    struct Range { std::uintptr_t begin, end; } range{};
    if (!copyMemory(collection + 0x120, &range, sizeof(range)) || !range.begin ||
        range.end < range.begin || (range.end - range.begin) % sizeof(std::uintptr_t) ||
        std::size_t(index) >= (range.end - range.begin) / sizeof(std::uintptr_t)) return {};
    return documentTrack(pointerAt(range.begin + std::size_t(index) * sizeof(std::uintptr_t)), address, *types);
}
} // namespace Unbound::MacNativeActiveTimeline
