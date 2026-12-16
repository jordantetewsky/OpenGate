// SPDX-License-Identifier: MIT
#pragma once
#include "nativedocumenttrackidentity.h"
#include <QApplication>
#include <QGraphicsObject>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsTextItem>
#include <QMetaProperty>
#include <QRegularExpression>
#include <QPointer>
#include <QThread>
#include <QUuid>

namespace Unbound::MacNativeEditTrackIdentity {
// Read the short track number printed by the native header. This can correlate
// two open views of the current timeline, but it is not a saved identity.
inline QString displayedNumber(QGraphicsObject *header, const QString &prefix) {
    if (!header || prefix.isEmpty()) return {};
    const QRegularExpression designator(
        QRegularExpression::anchoredPattern(QRegularExpression::escape(prefix) + "[1-9][0-9]*"));
    auto items = header->childItems();
    QString found;
    int visited = 0;
    while (!items.isEmpty() && ++visited <= 64) {
        const auto item = items.takeLast();
        items += item->childItems();
        QString text;
        if (const auto label = qgraphicsitem_cast<QGraphicsSimpleTextItem *>(item)) text = label->text();
        else if (const auto label = qgraphicsitem_cast<QGraphicsTextItem *>(item)) text = label->toPlainText();
        else if (const auto object = item->toGraphicsObject()) {
            const auto property = object->metaObject()->indexOfProperty("text");
            if (property >= 0) text = object->property("text").toString();
        }
        text = text.trimmed();
        if (!designator.match(text).hasMatch()) continue;
        if (!found.isEmpty() && found != text) return {};
        found = text;
    }
    return items.isEmpty() ? found : QString{};
}

using MacNativeDocumentTrackIdentity::Identity;

inline constexpr std::uintptr_t trackVtable = 0x11d2d9218ULL;

// Exact-image read of the document track behind an Edit header. Only explicit
// identity probes invoke the native Qt property getter.
inline Identity inspect(QGraphicsObject *header, bool includePortableId) {
    if (!qApp || QThread::currentThread() != qApp->thread() || !header ||
        !header->inherits("UiTiTrackControlItem"))
        return {};
    const auto &image = MacNativeImageVerification::supportedImage();
    if (!image.valid) return {};

    constexpr std::uintptr_t layerVtable = 0x11d4779b0ULL;
    const auto read = [](std::uintptr_t base, std::size_t offset, auto &value) {
        return base && offset <= std::numeric_limits<std::uintptr_t>::max() - base &&
            MacNativeImageVerification::copyMemory(base + offset, &value, sizeof(value));
    };
    Identity matched;
    int visited = 0;
    for (auto item : header->childItems()) {
        if (++visited > 32) return {};
        QPointer<QGraphicsObject> layer = item->toGraphicsObject();
        if (!layer || qstrcmp(layer->metaObject()->className(), "UiTiTrackLayerItem") != 0)
            continue;
        std::uintptr_t vtable = 0, weak = 0, track = 0;
        quint8 flags = 1;
        if (!read(quintptr(layer.data()), 0, vtable) || vtable != image.slide + layerVtable ||
            !read(quintptr(layer.data()), 0x30, weak) ||
            !read(weak, 0x20, flags) || (flags & 1) || !read(weak, 0, track))
            continue;
        auto candidate = MacNativeDocumentTrackIdentity::inspect(track, includePortableId);
        if (candidate.databaseId.isEmpty()) continue;
        std::uintptr_t sameWeak = 0, sameTrack = 0;
        if (!layer || !read(quintptr(layer.data()), 0x30, sameWeak) || sameWeak != weak ||
            !read(weak, 0x20, flags) || (flags & 1) || !read(weak, 0, sameTrack) || sameTrack != track)
            return {};
        if (!matched.databaseId.isEmpty() &&
            (matched.databaseId != candidate.databaseId || matched.portableId != candidate.portableId ||
             matched.model != candidate.model))
            return {};
        matched = std::move(candidate);
    }
    return matched;
}

inline QString localId(QGraphicsObject *header) { return inspect(header, false).databaseId; }

// Initialize a missing portable ID only when committing paint. Reuse the
// verified database UUID as the initial value so the open selection stays valid.
inline bool initializePortableId(QGraphicsObject *header, const QString &id) {
    QPointer<QGraphicsObject> alive = header;
    const auto before = inspect(header, true);
    if (!before.model || id.isEmpty()) return false;
    if (!before.portableId.isEmpty()) return before.portableId == id;
    if (before.databaseId != id) return false;
    const auto meta = before.model->metaObject();
    const int propertyIndex = meta->indexOfProperty("UniqueTrackId");
    if (propertyIndex < 0) return false;
    const auto property = meta->property(propertyIndex);
    if (property.userType() != QMetaType::QString || !property.isWritable() ||
        !property.write(before.model, id)) return false;
    const auto after = inspect(alive, true);
    return after.model == before.model && after.portableId == id;
}
} // namespace Unbound::MacNativeEditTrackIdentity
