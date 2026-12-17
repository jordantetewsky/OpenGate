// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightbusidentity.h"
#include <QApplication>
#include <QPointer>
#include <QRect>
#include <QThread>
#include <QVector>
#include <QWidget>
#include <optional>

namespace Unbound::MacNativeFairlightTrackSelection {
// The track controls use these row objects for native multiselect actions.
// Addresses are valid only during this GUI-thread snapshot. They are not
// document keys and must never be written to a project.
struct Row {
    std::uintptr_t track;
    bool selected;
    QRect bounds;
    int audioIndex;
    std::optional<MacNativeFairlightBusIdentity::Channel> busChannel;
};

inline QWidget *controlView(QWidget &origin) {
    for (auto widget = &origin; widget; widget = widget->parentWidget())
        if (widget->objectName() == "FL TrackControls" && widget->inherits("UiFLGLViewAdaptor"))
            return widget;
    return nullptr;
}

inline int audioIndex(std::uintptr_t track, const MacNativeFairlightRowBinding::Binding &binding) {
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t type = 0, getter = 0, ordinal = 0;
    if (!copyMemory(track, &type, sizeof(type))) return -1;
    if (type == binding.slide + binding.audio) ordinal = binding.slide + binding.audioOrdinal;
    else if (type == binding.slide + binding.group) {
        if (!copyMemory(type + 0x1c0, &getter, sizeof(getter)) || getter != binding.slide + binding.groupKind ||
            reinterpret_cast<int (*)(std::uintptr_t)>(getter)(track) != 0) return -1;
        ordinal = binding.slide + binding.groupOrdinal;
    } else return -1;
    if (!copyMemory(type + 0x390, &getter, sizeof(getter)) || getter != ordinal) return -1;
    return reinterpret_cast<int (*)(std::uintptr_t)>(getter)(track);
}

inline std::optional<QVector<Row>> read(const QPointer<QWidget> &controls) {
    if (!controls || !qApp || QThread::currentThread() != qApp->thread() ||
        !controls->isVisible() || controls->objectName() != "FL TrackControls" ||
        !controls->inherits("UiFLGLViewAdaptor")) return {};
    const auto binding = MacNativeFairlightRowBinding::resolve();
    if (!binding) return {};
    using MacNativeImageVerification::copyMemory;
    const auto view = std::uintptr_t(controls.data());
    constexpr std::size_t delegateMember = 0xc8;
    constexpr std::size_t rowsMember = 0x48;
    constexpr std::size_t trackMember = 0x110;
    constexpr std::size_t selectedMember = 0x128;
    struct Range { std::uintptr_t begin, end, capacity; } range{}, after{};
    std::uintptr_t type = 0, delegatePart = 0, delegate = 0;
    if (!copyMemory(view, &type, sizeof(type)) || type != binding->slide + binding->controls ||
        !copyMemory(view + delegateMember, &delegatePart, sizeof(delegatePart)) ||
        !copyMemory(delegatePart, &type, sizeof(type))) return {};
    constexpr std::array<std::uintptr_t, 4> adjustments{0, 0x10, 0x18, 0x30};
    for (std::size_t index = 0; index < adjustments.size(); ++index) {
        if (type == binding->slide + binding->delegate[index] && delegatePart >= adjustments[index]) {
            delegate = delegatePart - adjustments[index];
            break;
        }
    }
    if (!delegate || !copyMemory(delegate, &type, sizeof(type)) || type != binding->slide + binding->delegate[0] ||
        !copyMemory(delegate + rowsMember, &range, sizeof(range)) ||
        range.end < range.begin || range.capacity < range.end ||
        (range.end - range.begin) % sizeof(std::uintptr_t)) return {};
    const auto size = (range.end - range.begin) / sizeof(std::uintptr_t);
    if (size > 512) return {};
    QVector<std::uintptr_t> rowPointers(int(size), 0);
    if (size && !copyMemory(range.begin, rowPointers.data(), size * sizeof(std::uintptr_t))) return {};
    QVector<Row> rows;
    rows.reserve(int(size));
    for (const auto row : rowPointers) {
        std::uintptr_t track = 0;
        quint8 flags[2]{};
        qint32 edges[4]{};
        if (!row || !copyMemory(row + trackMember, &track, sizeof(track)) || !track ||
            !copyMemory(row + selectedMember, flags, sizeof(flags)) || flags[0] > 1 || flags[1] > 1 ||
            !copyMemory(row + 0x100, edges, sizeof(edges))) return {};
        QRect bounds;
        if (flags[1] && edges[2] > edges[0] && edges[3] > edges[1])
            bounds = QRect(edges[0], edges[1], edges[2] - edges[0], edges[3] - edges[1]);
        const auto bus = MacNativeFairlightBusIdentity::fromTrack(track, *binding);
        rows.append({track, flags[0] == 1, bounds, bus ? -1 : audioIndex(track, *binding), bus});
    }
    std::uintptr_t afterDelegate = 0;
    if (!controls || !copyMemory(view + delegateMember, &afterDelegate, sizeof(afterDelegate)) ||
        afterDelegate != delegatePart || !copyMemory(delegate + rowsMember, &after, sizeof(after)) ||
        after.begin != range.begin || after.end != range.end || after.capacity != range.capacity) return {};
    return rows;
}
} // namespace Unbound::MacNativeFairlightTrackSelection
