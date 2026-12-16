// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QApplication>
#include <QMetaProperty>
#include <QPointer>
#include <QThread>
#include <QUuid>

namespace Unbound::MacNativeDocumentTrackIdentity {
struct Identity {
    QString databaseId;
    QString portableId;
    QPointer<QObject> model;

    QString key() const { return portableId.isEmpty() ? databaseId : portableId; }
};

inline Identity inspect(std::uintptr_t track, bool includePortableId = true) {
    const auto &image = MacNativeImageVerification::supportedImage();
    if (!track || !image.valid || !qApp || QThread::currentThread() != qApp->thread()) return {};
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t vtable = 0, stringData = 0;
    qint32 length = 0;
    qint64 dataOffset = 0;
    if (!copyMemory(track, &vtable, sizeof(vtable)) ||
        vtable != image.slide + MacNativeImageVerification::documentTrackVtable ||
        !copyMemory(track + 0x18, &stringData, sizeof(stringData)) || !stringData ||
        !copyMemory(stringData + 4, &length, sizeof(length)) || length != 36 ||
        !copyMemory(stringData + 16, &dataOffset, sizeof(dataOffset)) ||
        dataOffset < 24 || dataOffset > 4096) return {};
    ushort data[36]{};
    if (!copyMemory(stringData + dataOffset, data, sizeof(data))) return {};
    const QUuid database(QString::fromUtf16(data, length));
    if (database.isNull()) return {};
    Identity result{database.toString(QUuid::WithoutBraces), {}, {}};
    if (!includePortableId) return result;

    const QPointer<QObject> model = reinterpret_cast<QObject *>(track);
    const auto meta = model->metaObject();
    if (qstrcmp(meta->className(), "Sm2TiTrack") != 0) return {};
    const int index = meta->indexOfProperty("UniqueTrackId");
    if (index < 0) return {};
    const auto property = meta->property(index);
    if (!property.isReadable() || property.userType() != QMetaType::QString) return {};
    const QUuid portable(property.read(model).toString());
    if (!model) return {};
    if (!portable.isNull()) result.portableId = portable.toString(QUuid::WithoutBraces);
    result.model = model;
    return result;
}

inline bool initializePortableId(const QPointer<QObject> &model, const QString &id) {
    const auto before = inspect(std::uintptr_t(model.data()));
    if (!before.model || id.isEmpty()) return false;
    if (!before.portableId.isEmpty()) return before.portableId == id;
    if (before.databaseId != id) return false;
    const auto meta = model->metaObject();
    const int index = meta->indexOfProperty("UniqueTrackId");
    if (index < 0) return false;
    const auto property = meta->property(index);
    return property.userType() == QMetaType::QString && property.isWritable() &&
        property.write(model, id) && model && inspect(std::uintptr_t(model.data())).portableId == id;
}
} // namespace Unbound::MacNativeDocumentTrackIdentity
