// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/timelinelanecommands.h"
#include "nativeactivetimeline.h"
#include "nativefairlighttrackselection.h"
#include "nativelanedocument.h"
#include <algorithm>

namespace Unbound::MacNativeFairlightLaneContext {
using Rows = QVector<MacNativeFairlightTrackSelection::Row>;

inline QVector<int> targetIndices(const Rows &rows, const MacNativeFairlightTrackSelection::Row &clicked) {
    QVector<int> targets;
    for (const auto &row : rows)
        if (row.audioIndex >= 0 && (row.track == clicked.track || (clicked.selected && row.selected)))
            targets.append(row.audioIndex);
    return targets;
}

inline std::optional<TimelineLaneCommands::Context> forTrack(
    QPointer<QWidget> controls, QPointer<QObject> sequence, const QVector<int> &targets,
    int clickedIndex, std::function<void()> refresh, TimelineLaneCommands::Present present,
    bool expandedHeader = false) {
    if (!controls || !sequence || clickedIndex < 0 || targets.isEmpty()) return {};
    QStringList keys;
    MacNativeLaneDocument::Tracks models;
    QHash<QString, int> trackIndices;
    QString clickedKey;
    for (const auto index : targets) {
        const auto model = MacNativeActiveTimeline::audioTrack(sequence, index);
        const auto identity = MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(model.data()));
        const QString key = identity.key();
        if (key.isEmpty() || models.contains(key)) return {};
        keys.append(key);
        models.insert(key, model);
        trackIndices.insert(key, index);
        if (index == clickedIndex) clickedKey = key;
    }
    const auto current = [controls, sequence, models, trackIndices] {
        if (!controls || !controls->isVisible() || !sequence ||
            MacNativeActiveTimeline::sequence() != sequence) return false;
        for (auto it = models.cbegin(); it != models.cend(); ++it)
            if (!it.value() || MacNativeActiveTimeline::audioTrack(sequence, trackIndices.value(it.key())) != it.value())
                return false;
        return true;
    };
    if (!current() || clickedKey.isEmpty()) return {};
    QString status;
    const auto owner = MacNativeTimelineLaneRecord::inspect(sequence, status, current);
    if (!expandedHeader)
        logEvent("lane-color.fairlight.context", {{"tracks", keys.size()}, {"owner_status", status}});
    if (!owner || !owner->manifest) return {};

    LaneTrackSelection selection;
    selection.setTrackOrder(keys);
    selection.replace(keys, clickedKey);
    auto metadata = MacNativeLaneDocument::bind(sequence, owner->mediaPoolItemId, current,
        [models](const QSet<QString> &needed) {
            MacNativeLaneDocument::Tracks result;
            for (const auto &key : needed) result.insert(key, models.value(key));
            return result;
        }, std::move(refresh));
    return TimelineLaneCommands::Context{std::move(selection), std::move(metadata), current, std::move(present),
        expandedHeader ? clickedKey : QString{}};
}

inline std::optional<TimelineLaneCommands::Context> resolve(
    QWidget &origin, QPoint globalPoint, std::function<void()> refresh, TimelineLaneCommands::Present present) {
    const QPointer<QWidget> controls = MacNativeFairlightTrackSelection::controlView(origin);
    if (!controls) return {};
    const auto rows = MacNativeFairlightTrackSelection::read(controls);
    const auto sequence = MacNativeActiveTimeline::sequence();
    if (!rows || !sequence) {
        logEvent("lane-color.fairlight.context", {{"native_rows", rows.has_value()}, {"sequence", bool(sequence)}});
        return {};
    }
    const auto point = controls->mapFromGlobal(globalPoint);
    const auto clicked = std::find_if(rows->cbegin(), rows->cend(), [point](const auto &row) {
        return row.bounds.contains(point);
    });
    if (clicked == rows->cend()) return {};
    return forTrack(controls, sequence, targetIndices(*rows, *clicked), clicked->audioIndex,
        std::move(refresh), std::move(present));
}
} // namespace Unbound::MacNativeFairlightLaneContext
