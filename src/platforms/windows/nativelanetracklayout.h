// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/lanecolortrackbindings.h"
#include "nativetimelineidentity.h"
#include <QCryptographicHash>
#include <QJsonArray>
#include <algorithm>

namespace Unbound::WindowsNativeLaneTrackLayout {
// Resolve Studio x64 stores the track item set as an MSVC tree. Read the
// same clip properties and hash format used by other OpenGate installations.
inline QString clipSignature(QObject &model, WindowsNativeImageIdentity::DocumentImage native, size_t &remaining) {
    using WindowsNativeEditTrackIdentity::read;
    using WindowsNativeTimelineIdentity::linked;
    const auto track = quintptr(&model);
    quintptr head = 0, root = 0;
    size_t count = 0;
    quint8 nil = 0;
    const auto itemsOffset = native.profile->trackSequence + sizeof(quintptr);
    if (!read(track, itemsOffset, head) || !read(track, itemsOffset + sizeof(quintptr), count) || !count ||
        !read(head, 0x19, nil) || nil != 1 || !read(head, 8, root)) return {};
    if (count >= remaining) {
        remaining = 0;
        return {};
    }
    remaining -= count;
    QVector<quintptr> pending{root};
    QSet<quintptr> visited;
    QVector<QByteArray> entries;
    while (!pending.isEmpty()) {
        const auto node = pending.takeLast();
        if (node == head) continue;
        quintptr left = 0, right = 0, table = 0;
        if (size_t(visited.size()) >= count || visited.contains(node) ||
            !read(node, 0x19, nil) || nil || !read(node, 0, left) || !read(node, 0x10, right)) return {};
        visited.insert(node);
        pending.append(left);
        pending.append(right);
        const auto clip = linked(node, 0x20);
        if (!read(clip, 0, table)) return {};
        const auto &types = native.profile->clipTypes;
        if (std::find(types.begin(), types.end(), table - native.base) == types.end()) continue;
        auto object = reinterpret_cast<QObject *>(clip);
        const auto start = object->property("Start").toString();
        const auto duration = object->property("Duration").toString();
        if (start.isEmpty() || duration.isEmpty()) return {};
        entries.append(QJsonDocument(QJsonArray{start, duration, object->property("Name").toString(),
            object->property("In").toString()}).toJson(QJsonDocument::Compact));
    }
    if (size_t(visited.size()) != count || entries.isEmpty()) return {};
    std::sort(entries.begin(), entries.end());
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto &entry : entries) {
        hash.addData(entry);
        hash.addData("\n", 1);
    }
    return QString::fromLatin1(hash.result().toHex());
}

inline LaneColorTrackBindings::Layout inspect(const QPointer<QObject> &sequence) {
    using namespace WindowsNativeEditTrackIdentity;
    using WindowsNativeTimelineIdentity::linked;
    const auto native = WindowsNativeImageIdentity::document();
    const auto address = quintptr(sequence.data());
    quintptr table = 0;
    if (!native || !qApp || QThread::currentThread() != qApp->thread() ||
        !read(address, 0, table) || table != native.base + native.profile->sequence) return {};
    const auto container = linked(address, native.profile->sequenceContainer);
    if (!read(container, 0, table) || table != native.base + native.profile->container) return {};

    LaneColorTrackBindings::Layout result;
    QSet<QString> keys;
    size_t remaining = 4096;
    for (int kind = 0; kind < 3; ++kind) {
        const QString group(QChar::fromLatin1("VAS"[kind]));
        struct Range { quintptr begin, end, capacity; } rows{};
        if (!read(container, native.profile->trackVectors[kind], rows) || rows.end < rows.begin ||
            rows.capacity < rows.end || (rows.end - rows.begin) % sizeof(quintptr)) return {};
        const auto count = (rows.end - rows.begin) / sizeof(quintptr);
        if (count > 512 || result.size() + count > 512) return {};
        for (size_t index = 0; index < count; ++index) {
            const auto track = linked(rows.begin, index * sizeof(quintptr));
            if (linked(track, native.profile->trackSequence) != address) return {};
            const auto identity = inspectModel(track);
            const auto key = identity.key();
            if (key.isEmpty() || !identity.model || keys.contains(key)) return {};
            keys.insert(key);
            const auto type = identity.model->property("Type");
            const auto subtype = identity.model->property("SubType");
            if (!type.isValid() || !subtype.isValid()) return {};
            result.append({key, group + '/' + type.toString() + '/' + subtype.toString(),
                identity.model->property("UserDefinedName").toString().trimmed().left(180),
                remaining ? clipSignature(*identity.model, native, remaining) : QString{},
                group + QString::number(index + 1)});
        }
    }
    if (!remaining)
        for (auto &entry : result) entry.clips.clear();
    return sequence && linked(address, native.profile->sequenceContainer) == container ? result : LaneColorTrackBindings::Layout{};
}
} // namespace Unbound::WindowsNativeLaneTrackLayout
