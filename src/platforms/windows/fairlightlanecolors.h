// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativecommandactivity.h"
#include "../../core/timelinelanecommands.h"
#include "nativefairlightrows.h"
#include "nativelanedocument.h"
#include <algorithm>

namespace Unbound::WindowsFairlightLaneColors {
inline WindowsNativeEditTrackIdentity::Identity audioTrack(const QPointer<QObject> &sequence, int index) {
    using namespace WindowsNativeEditTrackIdentity;
    using WindowsNativeTimelineIdentity::linked;
    const auto image = supportedImageBase();
    const auto address = quintptr(sequence.data());
    quintptr table = 0;
    if (!image || index < 0 || index >= 512 || !read(address, 0, table) || table != image + 0x89876c8) return {};
    const auto container = linked(address, 0x448);
    if (!read(container, 0, table) || table != image + 0x8997fe8) return {};
    quintptr first = 0, last = 0;
    if (!read(container, 0x118, first) || !read(container, 0x120, last) || last < first ||
        (last - first) % sizeof(quintptr) || size_t(index) >= (last - first) / sizeof(quintptr)) return {};
    const auto track = linked(first, size_t(index) * sizeof(quintptr));
    return linked(track, 0x150) == address ? inspectModel(track) : Identity{};
}

// Resolve's Fairlight track-control menu scopes the exact native rows. The
// saved audio keys are document UUIDs, and bus keys use Resolve's DSP channels.
inline std::optional<TimelineLaneCommands::Context> resolve(QWidget &origin, QPoint global) {
    const QPointer<QWidget> controls = WindowsNativeFairlightRows::controls(origin);
    if (!controls) return {};
    const auto rows = WindowsNativeFairlightRows::snapshot(controls);
    if (!rows) return {};
    const auto point = controls->mapFromGlobal(global);
    const auto clicked = std::find_if(rows->cbegin(), rows->cend(), [point](const auto &row) {
        return row.bounds.contains(point);
    });
    if (clicked == rows->cend()) return {};
    const auto sequence = WindowsNativeTimelineIdentity::activeSequence();
    const auto owner = WindowsNativeTimelineIdentity::inspectSequence(sequence);
    if (!owner.mediaPoolItem || !WindowsNativeLaneDocument::manifest(owner)) return {};

    struct Target { quintptr nativeTrack; QPointer<QObject> audio; int index; };
    QMap<QString, Target> targets;
    QStringList keys;
    QString clickedKey;
    for (const auto &row : *rows) {
        if (row.track != clicked->track && !(clicked->selected && row.selected)) continue;
        const auto track = row.busKey.isEmpty() ? audioTrack(sequence, row.audioIndex)
                                                 : WindowsNativeEditTrackIdentity::Identity{};
        const auto key = row.busKey.isEmpty() ? track.key() : row.busKey;
        if (key.isEmpty() || targets.contains(key)) return {};
        keys.append(key);
        targets.insert(key, {row.track, track.model, row.audioIndex});
        if (row.track == clicked->track) clickedKey = key;
    }
    if (clickedKey.isEmpty()) return {};

    const auto current = [controls, sequence, owner, targets] {
        if (!controls || !controls->isVisible() || !sequence ||
            WindowsNativeTimelineIdentity::activeSequence() != sequence ||
            WindowsNativeTimelineIdentity::inspectSequence(sequence).mediaPoolItem != owner.mediaPoolItem) return false;
        const auto rows = WindowsNativeFairlightRows::snapshot(controls);
        if (!rows) return false;
        for (auto it = targets.cbegin(); it != targets.cend(); ++it) {
            const auto live = std::find_if(rows->cbegin(), rows->cend(), [&](const auto &row) {
                return row.track == it->nativeTrack && (it->index >= 0 ? row.audioIndex == it->index : row.busKey == it.key());
            });
            if (live == rows->cend()) return false;
            if (it->index >= 0 && (!it->audio || audioTrack(sequence, it->index).model != it->audio)) return false;
        }
        return true;
    };
    auto metadata = WindowsNativeLaneDocument::bind(owner, current, [targets](const auto &before, const auto &after) {
        const auto oldTracks = QJsonDocument::fromJson(before).object()["tracks"].toObject();
        const auto newTracks = QJsonDocument::fromJson(after).object()["tracks"].toObject();
        for (auto it = targets.cbegin(); it != targets.cend(); ++it)
            if (it->index >= 0 && newTracks.contains(it.key()) && oldTracks.value(it.key()) != newTracks.value(it.key()) &&
                !WindowsNativeEditTrackIdentity::establishPortableIdForModel(it->audio, it.key())) return false;
        return true;
    });
    LaneTrackSelection selection;
    selection.setTrackOrder(keys);
    selection.replace(keys, clickedKey);
    return TimelineLaneCommands::Context{std::move(selection), std::move(metadata), current, {}, {}, {}, {},
                                         !clicked->busKey.isEmpty()};
}
} // namespace Unbound::WindowsFairlightLaneColors
