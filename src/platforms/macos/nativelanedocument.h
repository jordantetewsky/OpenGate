// SPDX-License-Identifier: MIT
#pragma once
#include "nativedocumenttrackidentity.h"
#include "nativelanehistory.h"
#include "nativelanehandoff.h"
#include "nativetimelinelanerecord.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

namespace Unbound::MacNativeLaneDocument {
using Tracks = QHash<QString, QPointer<QObject>>;
using FindTracks = std::function<Tracks(const QSet<QString> &)>;

inline LaneColorMetadata bind(QPointer<QObject> sequence, QString timelineId,
                              std::function<bool()> isCurrent, FindTracks findTracks,
                              std::function<void()> refreshed,
                              std::function<bool(const QString &)> validateNonTrack = {}) {
    const auto read = [sequence, timelineId, isCurrent]() -> std::optional<QByteArray> {
        if (!isCurrent()) return {};
        QString status;
        const auto owner = MacNativeTimelineLaneRecord::inspect(sequence, status, isCurrent);
        return owner && owner->mediaPoolItemId == timelineId
            ? MacNativeLaneHandoff::read(sequence, *owner, isCurrent) : std::nullopt;
    };
    return LaneColorMetadata(read,
        [sequence, timelineId, isCurrent, findTracks, refreshed, validateNonTrack](
            const QByteArray &expected, const QByteArray &updated) {
            if (!isCurrent()) return false;
            const auto previous = QJsonDocument::fromJson(expected).object()["tracks"].toObject();
            const auto next = QJsonDocument::fromJson(updated).object()["tracks"].toObject();
            QSet<QString> needed;
            for (auto it = next.begin(); it != next.end(); ++it)
                if (previous[it.key()] != it.value()) needed.insert(it.key());
            const auto changedTracks = needed.isEmpty() ? Tracks{} : findTracks(needed);
            for (const auto &key : needed)
                if (!changedTracks.value(key) && (!validateNonTrack || !validateNonTrack(key)))
                    return false;
            if (!isCurrent()) return false;
            return MacNativeLaneHistory::submit(expected, MacNativeLaneHandoff::bindTracks(sequence, updated),
                [sequence, timelineId, refreshed](const QByteArray &before, const QByteArray &after) {
                    QString status;
                    MacNativeTimelineLaneRecord::Change change{timelineId, before, after};
                    MacNativeTimelineLaneRecord::inspect(sequence, status,
                        [&] { return bool(sequence); }, &change);
                    if (change.applied && refreshed) refreshed();
                    logEvent("lane-color.timeline-write", {{"applied", change.applied},
                                                            {"owner_status", status}});
                    return change.applied;
                },
                [&](void *stack) {
                    if (!isCurrent()) return false;
                    QString status;
                    MacNativeTimelineLaneRecord::Change request{timelineId, expected, updated};
                    const auto owner = MacNativeTimelineLaneRecord::inspect(sequence, status, isCurrent, &request, stack);
                    if (!owner || owner->mediaPoolItemId != timelineId || !owner->manifest ||
                        *owner->manifest != expected || status == "media-pool-metadata-uninitialized" ||
                        !isCurrent()) return false;
                    for (auto it = changedTracks.cbegin(); it != changedTracks.cend(); ++it)
                        if (!MacNativeDocumentTrackIdentity::initializePortableId(it.value(), it.key())) return false;
                    return true;
                });
        }, [sequence, isCurrent] {
            return isCurrent() ? MacNativeLaneHandoff::liveKeys(sequence) : QSet<QString>{};
        });
}
} // namespace Unbound::MacNativeLaneDocument
