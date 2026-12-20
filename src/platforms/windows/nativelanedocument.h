// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolormetadata.h"
#include "nativelanehistory.h"
#include "nativelanetracklayout.h"

namespace Unbound::WindowsNativeLaneDocument {
using Owner = WindowsNativeTimelineIdentity::Identity;
using EditPreparation = std::function<bool(const QByteArray &, const QByteArray &)>;

inline QByteArray reconcile(const Owner &owner, const QByteArray &raw, bool forWrite) {
    if (raw.isEmpty() || !owner.sequence) return raw;
    const auto document = QJsonDocument::fromJson(raw).object();
    if (document["schema"] != 1 || !document["tracks"].isObject()) return raw;
    const auto id = WindowsNativeEditTrackIdentity::databaseUuid(quintptr(owner.sequence.data()));
    if (id.isEmpty()) return raw;
    if (!forWrite) {
        const auto bindings = document["trackBindings"].toObject();
        const auto imported = std::any_of(bindings.constBegin(), bindings.constEnd(), [&](const auto &value) {
            const auto binding = value.toObject();
            const auto authored = binding["owner"].toString();
            return !authored.isEmpty() && authored != id && !binding["unresolved"].toBool();
        });
        if (!imported) return raw;
    }
    const auto layout = WindowsNativeLaneTrackLayout::inspect(owner.sequence);
    const auto updated = LaneColorTrackBindings::reconcile(document, layout, id);
    if (updated == document) return raw;
    const auto bytes = QJsonDocument(updated).toJson(QJsonDocument::Compact);
    return bytes.size() <= WindowsNativeLaneRecord::maximumBytes ? bytes : raw;
}

inline std::optional<QByteArray> manifest(const Owner &owner) {
    const auto raw = WindowsNativeLaneRecord::manifest(owner);
    return raw ? std::optional<QByteArray>{reconcile(owner, *raw, false)} : std::nullopt;
}

inline LaneColorMetadata bind(Owner owner, std::function<bool()> current, EditPreparation prepare) {
    return LaneColorMetadata([owner, current] {
        return current() ? manifest(owner) : std::nullopt;
    }, [owner, current, prepare](const QByteArray &before, const QByteArray &after) {
        if (!current()) return false;
        const auto raw = WindowsNativeLaneRecord::manifest(owner);
        if (!raw || reconcile(owner, *raw, false) != before || !current() ||
            (prepare && !prepare(before, after)) || !current()) return false;
        return WindowsNativeLaneHistory::replace(owner, *raw, reconcile(owner, after, true));
    }, [owner, current] {
        QSet<QString> keys;
        if (current())
            for (const auto &row : WindowsNativeLaneTrackLayout::inspect(owner.sequence)) keys.insert(row.uuid);
        return keys;
    });
}
} // namespace Unbound::WindowsNativeLaneDocument
