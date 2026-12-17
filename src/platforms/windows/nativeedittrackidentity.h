// SPDX-License-Identifier: MIT
#pragma once
#include "windowsheaders.h"
#include <QApplication>
#include <QGraphicsObject>
#include <QMetaProperty>
#include <QPointer>
#include <QThread>
#include <QUuid>
#include <limits>

namespace Unbound::WindowsNativeEditTrackIdentity {
struct Identity {
    QString databaseId;
    QString portableId;
    QPointer<QObject> model;
    QString key() const { return portableId.isEmpty() ? databaseId : portableId; }
};

// Resolve Studio 21.1.1 x64. Unknown images may still use session-only Edit
// selection. The document path checks the PE and both native class identities.
inline constexpr quintptr layerVtable = 0x7ce65f0;
inline constexpr quintptr trackVtable = 0x898a450;

template <typename T>
bool read(quintptr base, size_t offset, T &value) {
    if (!base || offset > std::numeric_limits<quintptr>::max() - base) return false;
    SIZE_T copied = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(base + offset),
                             &value, sizeof(value), &copied) && copied == sizeof(value);
}

inline quintptr supportedImageBase() {
    static const auto image = []() -> quintptr {
        const auto base = reinterpret_cast<quintptr>(GetModuleHandleW(nullptr));
        IMAGE_DOS_HEADER dos{};
        IMAGE_NT_HEADERS64 pe{};
        if (!read(base, 0, dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0 ||
            dos.e_lfanew > 4096 || !read(base, dos.e_lfanew, pe) || pe.Signature != IMAGE_NT_SIGNATURE ||
            pe.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 || pe.FileHeader.TimeDateStamp != 0x6abdeef4 ||
            pe.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
            pe.OptionalHeader.SizeOfImage != 0x250fd000 || pe.OptionalHeader.CheckSum != 0x249c7ce0)
            return 0;
        return base;
    }();
    return image;
}

inline QString databaseUuid(quintptr track) {
    quintptr stringData = 0;
    qint32 length = 0;
    qint64 dataOffset = 0;
    ushort data[36]{};
    if (!read(track, 0x18, stringData) || !read(stringData, 4, length) || length != 36 ||
        !read(stringData, 16, dataOffset) || dataOffset < 24 || dataOffset > 4096 ||
        !read(stringData, static_cast<size_t>(dataOffset), data))
        return {};
    const QUuid id(QString::fromUtf16(data, length));
    return id.isNull() ? QString{} : id.toString(QUuid::WithoutBraces);
}

inline quintptr trackForLayer(quintptr layer, quintptr image) {
    quintptr table = 0, weak = 0, track = 0;
    quint8 flags = 1;
    if (!read(layer, 0, table) || table != image + layerVtable ||
        !read(layer, 0x30, weak) || !read(weak, 0x20, flags) || flags ||
        !read(weak, 0, track) || !read(track, 0, table) || table != image + trackVtable)
        return 0;
    return track;
}

inline Identity inspectModel(quintptr track, bool includePortableId = true) {
    const auto image = supportedImageBase();
    quintptr table = 0;
    if (!image || !qApp || QThread::currentThread() != qApp->thread() ||
        !read(track, 0, table) || table != image + trackVtable) return {};
    Identity result{databaseUuid(track), {}, {}};
    if (result.databaseId.isEmpty() || !includePortableId) return result;
    QPointer<QObject> model = reinterpret_cast<QObject *>(track);
    const auto meta = model->metaObject();
    if (qstrcmp(meta->className(), "Sm2TiTrack") != 0) return {};
    const auto index = meta->indexOfProperty("UniqueTrackId");
    if (index < 0) return {};
    const auto property = meta->property(index);
    if (!property.isReadable() || property.userType() != QMetaType::QString) return {};
    const QUuid portable(property.read(model).toString());
    if (!model) return {};
    if (!portable.isNull()) result.portableId = portable.toString(QUuid::WithoutBraces);
    result.model = model;
    return result;
}

inline Identity inspect(QGraphicsObject *header, bool includePortableId = true) {
    const auto image = supportedImageBase();
    if (!image || !qApp || QThread::currentThread() != qApp->thread() || !header ||
        !header->inherits("UiTiTrackControlItem")) return {};

    const auto children = header->childItems();
    if (children.size() > 32) return {};
    quintptr matchedTrack = 0;
    QPointer<QGraphicsObject> matchedLayer;
    for (auto child : children) {
        const auto layer = child->toGraphicsObject();
        if (!layer || qstrcmp(layer->metaObject()->className(), "UiTiTrackLayerItem") != 0) continue;
        const auto track = trackForLayer(quintptr(layer), image);
        if (!track) continue;
        if (matchedTrack && matchedTrack != track) return {};
        matchedTrack = track;
        matchedLayer = layer;
    }
    const auto result = inspectModel(matchedTrack, includePortableId);
    return matchedLayer && trackForLayer(quintptr(matchedLayer.data()), image) == matchedTrack ? result : Identity{};
}

inline bool establishPortableIdForModel(const QPointer<QObject> &model, const QString &key) {
    const auto current = inspectModel(quintptr(model.data()));
    if (!current.model || key.isEmpty()) return false;
    if (!current.portableId.isEmpty()) return current.portableId == key;
    if (current.databaseId != key) return false;
    const auto meta = current.model->metaObject();
    const auto index = meta->indexOfProperty("UniqueTrackId");
    if (index < 0) return false;
    const auto property = meta->property(index);
    return property.userType() == QMetaType::QString && property.isWritable() &&
           property.write(current.model, key) && current.model && inspectModel(quintptr(model.data())).portableId == key;
}

inline bool establishPortableId(QGraphicsObject *header, const QString &key) {
    return establishPortableIdForModel(inspect(header).model, key);
}
} // namespace Unbound::WindowsNativeEditTrackIdentity
