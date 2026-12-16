// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/diagnostics.h"
#include "../../core/lanecolormetadata.h"
#include "nativelanetracklayout.h"
#include "nativetimelinelanerecord.h"

namespace Unbound::MacNativeLaneHandoff {
using Owner = MacNativeTimelineLaneRecord::Identity;

inline QByteArray bindTracks(const QPointer<QObject> &sequence, const QByteArray &raw) {
    if (raw.isEmpty() || !sequence) return raw;
    const auto document = QJsonDocument::fromJson(raw).object();
    if (!LaneColorMetadata([raw] { return std::optional<QByteArray>{raw}; }, {}).snapshot()) return raw;
    const auto ownerId = MacNativeDocumentTrackIdentity::databaseUuid(std::uintptr_t(sequence.data()));
    const auto layout = MacNativeLaneTrackLayout::inspect(sequence);
    const auto updated = LaneColorTrackBindings::reconcile(document, layout, ownerId);
    if (updated == document) return raw;
    const auto bytes = QJsonDocument(updated).toJson(QJsonDocument::Compact);
    return bytes.size() <= 256 * 1024 ? bytes : raw;
}

inline std::optional<QByteArray> read(const QPointer<QObject> &sequence, const Owner &owner,
                                     const std::function<bool()> &current) {
    if (!owner.manifest || owner.manifest->isEmpty() || !current()) return owner.manifest;
    const auto &raw = *owner.manifest;
    // Both timeline pages and the mixer ask for the same record. Refresh
    // bindings outside their paint passes, once for each observed record.
    struct Observation {
        QPointer<QObject> sequence;
        QByteArray manifest;
    };
    static Observation observed;
    if (observed.sequence == sequence && observed.manifest == raw) return raw;
    observed = {sequence, raw};
    const auto document = QJsonDocument::fromJson(raw).object();
    const auto bindings = document["trackBindings"].toObject();
    const auto sequenceId = MacNativeDocumentTrackIdentity::databaseUuid(std::uintptr_t(sequence.data()));
    bool imported = false;
    for (const auto &entry : bindings) {
        const auto anchor = entry.toObject();
        const auto authored = anchor["owner"].toString();
        imported |= !authored.isEmpty() && authored != sequenceId && !anchor["unresolved"].toBool();
    }
    if (!bindings.isEmpty() && !imported) return raw;
    const auto updated = bindTracks(sequence, raw);
    if (updated == raw || !current()) return raw;
    // Checkpointing an existing project or reopening an import updates its
    // portable binding. User color changes still go through native Undo.
    QString status;
    MacNativeTimelineLaneRecord::Change change{owner.mediaPoolItemId, raw, updated};
    MacNativeTimelineLaneRecord::inspect(sequence, status, current, &change);
    if (!change.applied) return raw;
    observed.manifest = updated;
    logEvent("lane-color.handoff.bindings-updated", {});
    return updated;
}

inline QSet<QString> liveKeys(const QPointer<QObject> &sequence) {
    QSet<QString> keys;
    for (auto kind : {MacNativeActiveTimeline::TrackKind::Video, MacNativeActiveTimeline::TrackKind::Audio,
                      MacNativeActiveTimeline::TrackKind::Subtitle}) {
        const auto tracks = MacNativeActiveTimeline::tracks(sequence, kind);
        if (!tracks) return {};
        for (const auto &track : *tracks) {
            const auto key = MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(track.data())).key();
            if (key.isEmpty()) return {};
            keys.insert(key);
        }
    }
    return keys;
}
} // namespace Unbound::MacNativeLaneHandoff
