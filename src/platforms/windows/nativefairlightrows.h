// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"
#include "nativefairlightprofile.h"
#include <QRect>
#include <QVector>
#include <QWidget>
#include <optional>

namespace Unbound::WindowsNativeFairlightRows {
struct Row {
    quintptr track = 0;
    QRect bounds;
    QString busKey;
    int audioIndex = -1;
    bool selected = false;
};

inline QWidget *controls(QWidget &origin) {
    for (auto widget = &origin; widget; widget = widget->parentWidget())
        if (widget->objectName() == "FL TrackControls" && widget->inherits("UiFLGLViewAdaptor")) return widget;
    return nullptr;
}

// Fairlight clip paint only consumes the original layout.
inline quintptr imageBase() {
    const auto lane = WindowsNativeImageIdentity::fairlight();
    return lane.profile == &WindowsNativeFairlightProfile::studio2111 ? lane.base : 0;
}

inline QString busKey(int dspKind, int id, int flexDspKind = 25) {
    if (id < 0) return {};
    if (dspKind == flexDspKind) return QStringLiteral("fairlight-flexbus-") + QString::number(id);
    switch (dspKind) {
    case 1: case 3: case 5: case 6: case 7:
        return QStringLiteral("fairlight-bus-%1-%2").arg(dspKind).arg(id);
    default: return {};
    }
}

inline void identify(Row &row, WindowsNativeImageIdentity::FairlightImage binding) {
    using WindowsNativeImageIdentity::read;
    const auto &profile = *binding.profile;
    const auto base = binding.base;
    quintptr table = 0, kind = 0, ordinal = 0, channel = 0;
    if (!read(row.track, 0, table) || !read(table, profile.kindSlot, kind)) return;
    const auto matches = [&](const auto &type) {
        return table == base + type.table && kind == base + type.kind;
    };
    const auto *type = matches(profile.audio) ? &profile.audio :
                       matches(profile.group) ? &profile.group :
                       matches(profile.bus) ? &profile.bus : nullptr;
    if (!type) return;
    using Getter = int (*)(quintptr);
    const int trackKind = reinterpret_cast<Getter>(kind)(row.track);
    if (type->ordinal && trackKind == 0 && read(table, profile.ordinalSlot, ordinal) &&
        ordinal == base + type->ordinal) {
        row.audioIndex = reinterpret_cast<Getter>(ordinal)(row.track);
        return;
    }
    if (!type->channel || (type == &profile.group && trackKind != profile.flexRowKind) ||
        !read(table, profile.channelSlot, channel) || channel != base + type->channel) return;
    const auto dspKind = WindowsNativeFairlightProfile::nativeDspKind(profile, trackKind);
    row.busKey = busKey(dspKind, reinterpret_cast<Getter>(channel)(row.track), profile.flexDspKind);
}

inline std::optional<QVector<Row>> snapshot(const QPointer<QWidget> &widget) {
    using WindowsNativeEditTrackIdentity::read;
    const auto binding = WindowsNativeImageIdentity::fairlight();
    if (!binding || !qApp || QThread::currentThread() != qApp->thread() || !widget ||
        !widget->isVisible() || controls(*widget) != widget.data()) return {};
    const auto image = binding.base;
    const auto &profile = *binding.profile;
    quintptr type = 0, part = 0, delegate = 0;
    const auto view = quintptr(widget.data());
    if (!read(view, 0, type) || type != image + profile.controls ||
        !read(view, profile.delegatePointer, part) || !read(part, 0, type)) return {};
    if (type == image + profile.delegate[0]) delegate = part;
    else if (type == image + profile.delegate[1]) delegate = part - 0x10;
    else if (type == image + profile.delegate[2]) delegate = part - 0x18;
    else if (type == image + profile.delegate[3]) delegate = part - 0x30;
    struct Range { quintptr begin, end, capacity; } range{}, after{};
    if (!read(delegate, 0, type) || type != image + profile.delegate[0] || !read(delegate, 0x48, range) ||
        range.end < range.begin || range.capacity < range.end || (range.end - range.begin) % sizeof(quintptr)) return {};
    const auto count = (range.end - range.begin) / sizeof(quintptr);
    if (count > 512) return {};
    QVector<Row> result;
    for (size_t i = 0; i < count; ++i) {
        quintptr pointer = 0;
        qint32 edges[4]{};
        quint8 flags[2]{};
        Row row;
        if (!read(range.begin, i * sizeof(quintptr), pointer) || !read(pointer, profile.rowTrack, row.track) ||
            !row.track || !read(pointer, profile.rowBounds, edges) || !read(pointer, profile.rowFlags, flags) ||
            flags[0] > 1 || flags[1] > 1) return {};
        if (flags[1] && edges[2] > edges[0] && edges[3] > edges[1])
            row.bounds = QRect(edges[0], edges[1], edges[2] - edges[0], edges[3] - edges[1]);
        row.selected = flags[0];
        identify(row, binding);
        result.append(row);
    }
    quintptr current = 0;
    if (!widget || !read(view, profile.delegatePointer, current) || part != current || !read(delegate, 0x48, after) ||
        range.begin != after.begin || range.end != after.end || range.capacity != after.capacity) return {};
    return result;
}
} // namespace Unbound::WindowsNativeFairlightRows
