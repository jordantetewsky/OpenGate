// SPDX-License-Identifier: MIT
#pragma once
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QVector>

namespace Unbound::LaneColorTrackBindings {
// A display number is kept for recovery UI only. The matcher never uses it.
struct Track {
    QString uuid;
    QString kind;
    QString name;
    QString clips;
    QString label;
};
using Layout = QVector<Track>;

inline QJsonObject anchors(const Layout &layout) {
    QHash<QString, int> names, contents;
    for (const auto &track : layout) {
        if (!track.name.isEmpty()) ++names[track.kind + '\n' + track.name];
        if (!track.clips.isEmpty()) ++contents[track.kind + '\n' + track.clips];
    }
    QJsonObject result;
    for (const auto &track : layout) {
        QJsonObject anchor{{"kind", track.kind}, {"label", track.label}};
        if (!track.name.isEmpty() && names.value(track.kind + '\n' + track.name) == 1)
            anchor.insert("name", track.name);
        if (!track.clips.isEmpty() && contents.value(track.kind + '\n' + track.clips) == 1)
            anchor.insert("clips", track.clips);
        result.insert(track.uuid, anchor);
    }
    return result;
}

// Resolve can regenerate UUIDs during import. Exact UUID matches reserve their
// tracks first. A fallback must describe one source tint and one live track.
inline QJsonObject reconcile(QJsonObject document, const Layout &layout, const QString &owner) {
    if (document["schema"] != 1 || !document["tracks"].isObject() || layout.isEmpty() || owner.isEmpty())
        return document;
    auto tints = document["tracks"].toObject();
    auto saved = document.value("trackBindings").toObject();
    const auto live = anchors(layout);
    QHash<QString, QString> proposals;
    QHash<QString, int> claimants;
    for (auto it = tints.constBegin(); it != tints.constEnd(); ++it) {
        if (live.contains(it.key())) continue;
        const auto source = saved.value(it.key()).toObject();
        const auto previousOwner = source["owner"].toString();
        if (source["kind"].toString().isEmpty() || previousOwner.isEmpty() ||
            previousOwner == owner || source["unresolved"].toBool()) continue;
        QString named, content;
        for (auto candidate = live.constBegin(); candidate != live.constEnd(); ++candidate) {
            const auto target = candidate.value().toObject();
            if (target["kind"] != source["kind"]) continue;
            if (source.contains("name") && source["name"] == target["name"]) named = candidate.key();
            if (source.contains("clips") && source["clips"] == target["clips"]) content = candidate.key();
        }
        if (!named.isEmpty() && !content.isEmpty() && named != content) continue;
        // A name can recover an empty track. A different clip signature
        // may belong to a replacement that inherited the deleted track's name.
        const auto match = source.contains("clips") ? content : named;
        if (match.isEmpty() || tints.contains(match)) continue;
        proposals.insert(it.key(), match);
        ++claimants[match];
    }
    for (auto it = proposals.cbegin(); it != proposals.cend(); ++it) {
        if (claimants.value(it.value()) != 1) continue;
        const auto tint = tints.value(it.key()).toObject();
        tints.remove(it.key());
        tints.insert(it.value(), tint);
        saved.remove(it.key());
    }
    for (const auto &key : saved.keys())
        if (!tints.contains(key)) saved.remove(key);
    for (auto it = tints.constBegin(); it != tints.constEnd(); ++it) {
        if (live.contains(it.key())) {
            auto anchor = live.value(it.key()).toObject();
            anchor.insert("owner", owner);
            saved.insert(it.key(), anchor);
        } else if (saved.contains(it.key())) {
            auto anchor = saved.value(it.key()).toObject();
            anchor.insert("unresolved", true);
            saved.insert(it.key(), anchor);
        }
    }
    if (!saved.isEmpty() || document.contains("trackBindings")) document.insert("trackBindings", saved);
    document.insert("tracks", tints);
    return document;
}
} // namespace Unbound::LaneColorTrackBindings
