// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolortrackbindings.h"
#include "nativeactivetimeline.h"
#include "nativedocumenttrackidentity.h"
#include <QCryptographicHash>
#include <QJsonArray>
#include <algorithm>

namespace Unbound::MacNativeLaneTrackLayout {
using MacNativeActiveTimeline::pointerAt;
using MacNativeActiveTimeline::weakTarget;
using MacNativeImageVerification::copyMemory;

// The verified Sm2TiTrack::Items storage follows its Sequence reference.
// Collect content signatures from live timeline items.
inline QString clipSignature(const QPointer<QObject> &track,
                             const MacNativeColorDocumentTypes::Types &types, std::size_t &remaining) {
    struct Tree { std::uintptr_t first, root, count; } tree{};
    const auto address = std::uintptr_t(track.data());
    const auto itemsOffset = types.trackSequenceOffset + sizeof(std::uintptr_t);
    if (!copyMemory(address + itemsOffset, &tree, sizeof(tree)) || !tree.count) return {};
    if (tree.count >= remaining) {
        remaining = 0;
        return {};
    }
    remaining -= tree.count;
    struct Node {
        std::uintptr_t left, right, parent, color, weak;
    };
    QVector<std::uintptr_t> pending{tree.root};
    QSet<std::uintptr_t> visited;
    QVector<QByteArray> entries;
    while (!pending.isEmpty()) {
        const auto next = pending.takeLast();
        Node node{};
        if (visited.contains(next) || std::size_t(visited.size()) >= tree.count ||
            !copyMemory(next, &node, sizeof(node))) return {};
        visited.insert(next);
        if (node.left) pending.append(node.left);
        if (node.right) pending.append(node.right);
        const auto item = weakTarget(node.weak, types.expiredMask);
        const auto type = pointerAt(item);
        if (type < types.slide) continue;
        const auto table = type - types.slide;
        if (std::find(types.timelineItemTables.begin(), types.timelineItemTables.end(), table) ==
            types.timelineItemTables.end()) continue;
        const auto object = reinterpret_cast<QObject *>(item);
        const auto start = object->property("Start").toString();
        const auto duration = object->property("Duration").toString();
        if (start.isEmpty() || duration.isEmpty()) return {};
        entries.append(QJsonDocument(QJsonArray{start, duration, object->property("Name").toString(),
                                               object->property("In").toString()})
                           .toJson(QJsonDocument::Compact));
    }
    if (std::size_t(visited.size()) != tree.count || entries.isEmpty()) return {};
    std::sort(entries.begin(), entries.end());
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto &entry : entries) {
        hash.addData(entry);
        hash.addData("\n", 1);
    }
    return QString::fromLatin1(hash.result().toHex());
}

inline LaneColorTrackBindings::Layout inspect(const QPointer<QObject> &sequence) {
    using Kind = MacNativeActiveTimeline::TrackKind;
    const auto types = MacNativeColorDocumentTypes::resolve();
    if (!types || !sequence) return {};
    LaneColorTrackBindings::Layout layout;
    QSet<QString> seen;
    std::size_t remaining = 4096;
    for (const auto kind : {Kind::Video, Kind::Audio, Kind::Subtitle}) {
        const auto tracks = MacNativeActiveTimeline::tracks(sequence, kind);
        if (!tracks || layout.size() + tracks->size() > 512) return {};
        const QString group = kind == Kind::Video ? "V" : kind == Kind::Audio ? "A" : "S";
        for (int i = 0; i < tracks->size(); ++i) {
            const auto &track = tracks->at(i);
            const auto identity = MacNativeDocumentTrackIdentity::inspect(std::uintptr_t(track.data()));
            const auto uuid = identity.key();
            if (uuid.isEmpty() || seen.contains(uuid)) return {};
            seen.insert(uuid);
            const auto type = track->property("Type");
            const auto subtype = track->property("SubType");
            if (!type.isValid() || !subtype.isValid()) return {};
            layout.append({uuid, group + '/' + type.toString() + '/' + subtype.toString(),
                           track->property("UserDefinedName").toString().trimmed().left(180),
                           clipSignature(track, *types, remaining), group + QString::number(i + 1)});
        }
    }
    // An incomplete scan cannot establish that clip contents are unique.
    if (!remaining)
        for (auto &track : layout) track.clips.clear();
    return layout;
}
} // namespace Unbound::MacNativeLaneTrackLayout
