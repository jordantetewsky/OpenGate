// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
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

struct Identity {
    QString databaseId;
    QString portableId;
    QPointer<QObject> model;
};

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
        std::uintptr_t vtable = 0, weak = 0, track = 0, modelTable = 0, stringData = 0;
        quint8 flags = 1;
        qint32 length = 0;
        qint64 dataOffset = 0;
        if (!read(quintptr(layer.data()), 0, vtable) || vtable != image.slide + layerVtable ||
            !read(quintptr(layer.data()), 0x30, weak) ||
            !read(weak, 0x20, flags) || (flags & 1) ||
            !read(weak, 0, track) || !read(track, 0, modelTable) || modelTable != image.slide + trackVtable ||
            !read(track, 0x18, stringData) || !read(stringData, 4, length) ||
            !read(stringData, 16, dataOffset) || length != 36 || dataOffset < 24 || dataOffset > 4096)
            continue;
        char16_t data[36]{};
        if (!read(stringData, std::size_t(dataOffset), data)) continue;
        const QUuid parsed(QString::fromUtf16(reinterpret_cast<const ushort *>(data), length));
        if (parsed.isNull()) continue;

        std::uintptr_t sameWeak = 0, sameTrack = 0, sameTable = 0, sameData = 0;
        if (!layer || !read(quintptr(layer.data()), 0x30, sameWeak) || sameWeak != weak ||
            !read(weak, 0x20, flags) || (flags & 1) || !read(weak, 0, sameTrack) || sameTrack != track ||
            !read(track, 0, sameTable) || sameTable != modelTable ||
            !read(track, 0x18, sameData) || sameData != stringData)
            return {};
        Identity candidate{parsed.toString(QUuid::WithoutBraces), {}, {}};
        if (includePortableId) {
            QPointer<QObject> model = reinterpret_cast<QObject *>(track);
            const auto meta = model->metaObject();
            if (qstrcmp(meta->className(), "Sm2TiTrack") != 0) return {};
            const int index = meta->indexOfProperty("UniqueTrackId");
            if (index < 0) return {};
            const auto property = meta->property(index);
            if (!property.isReadable() || property.userType() != QMetaType::QString) return {};
            const auto value = property.read(model).toString();
            if (!model || !layer || !read(quintptr(layer.data()), 0x30, sameWeak) || sameWeak != weak ||
                !read(weak, 0x20, flags) || (flags & 1) || !read(weak, 0, sameTrack) || sameTrack != track)
                return {};
            const QUuid portable(value);
            if (!portable.isNull()) candidate.portableId = portable.toString(QUuid::WithoutBraces);
            candidate.model = model;
        }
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
