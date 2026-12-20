// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"

namespace Unbound::WindowsNativeTimelineIdentity {
struct Identity {
    QString sequenceId;
    QString mediaPoolItemId;
    QPointer<QObject> mediaPoolItem;
    quintptr mediaPoolHandle = 0;
    QPointer<QObject> sequence;
};

inline quintptr linked(quintptr owner, size_t offset) {
    using WindowsNativeEditTrackIdentity::read;
    quintptr handle = 0, target = 0;
    quint8 flags = 1;
    return read(owner, offset, handle) && read(handle, 0x20, flags) && !flags &&
        read(handle, 0, target) ? target : 0;
}

// Resolve Studio x64 properties: Sm2TiTrack::Sequence,
// Sm2Sequence::Parent, Sm2Timeline::Sequence and Sm2Timeline::MpTimelineClip.
// Get the stable owner of the lane manifest without accessing its contents.
inline Identity inspectSequence(const QPointer<QObject> &sequenceModel) {
    using namespace WindowsNativeEditTrackIdentity;
    const auto native = WindowsNativeImageIdentity::document();
    if (!native || !qApp || QThread::currentThread() != qApp->thread() || !sequenceModel) return {};
    const auto typed = [native](quintptr object, quintptr vtable) {
        quintptr actual = 0;
        return read(object, 0, actual) && actual == native.base + vtable;
    };
    const auto sequence = quintptr(sequenceModel.data());
    if (!typed(sequence, native.profile->sequence)) return {};
    const auto timeline = linked(sequence, 0x1d8);
    if (!typed(timeline, native.profile->timeline) || linked(timeline, 0x110) != sequence) return {};
    quintptr mediaHandle = 0;
    if (!read(timeline, 0x108, mediaHandle)) return {};
    const auto media = linked(timeline, 0x108);
    if (!typed(media, native.profile->media)) return {};

    const auto propertyUuid = [](quintptr object, const char *name) -> QString {
        const QPointer<QObject> live = reinterpret_cast<QObject *>(object);
        const auto meta = live->metaObject();
        const auto index = meta->indexOfProperty(name);
        if (index < 0) return {};
        const auto property = meta->property(index);
        if (!property.isReadable() || property.userType() != QMetaType::QString) return {};
        const QUuid value(property.read(live).toString());
        return live && !value.isNull() ? value.toString(QUuid::WithoutBraces) : QString{};
    };
    const auto stillCurrent = [&] {
        return sequenceModel && linked(sequence, 0x1d8) == timeline &&
            linked(timeline, 0x110) == sequence && linked(timeline, 0x108) == media;
    };
    const auto sequenceId = propertyUuid(sequence, "UniqueSequenceId");
    if (sequenceId.isEmpty() || !stillCurrent()) return {};
    const auto mediaId = propertyUuid(media, "UniqueMediaPoolItemId");
    if (mediaId.isEmpty() || !stillCurrent()) return {};
    quintptr currentHandle = 0;
    if (!read(timeline, 0x108, currentHandle) || currentHandle != mediaHandle) return {};
    return {sequenceId, mediaId, reinterpret_cast<QObject *>(media), mediaHandle,
            sequenceModel};
}

inline Identity inspect(const QPointer<QObject> &track) {
    using namespace WindowsNativeEditTrackIdentity;
    const auto native = WindowsNativeImageIdentity::document();
    const auto address = quintptr(track.data());
    quintptr table = 0;
    if (!native || !qApp || QThread::currentThread() != qApp->thread() ||
        !read(address, 0, table) || table != native.base + native.profile->track) return {};
    const auto sequence = linked(address, native.profile->trackSequence);
    if (!read(sequence, 0, table) || table != native.base + native.profile->sequence) return {};
    auto owner = inspectSequence(reinterpret_cast<QObject *>(sequence));
    return track && linked(address, native.profile->trackSequence) == sequence ? owner : Identity{};
}

inline QPointer<QObject> activeSequence() {
    using namespace WindowsNativeEditTrackIdentity;
    const auto native = WindowsNativeImageIdentity::document();
    if (!native || !qApp || QThread::currentThread() != qApp->thread()) return {};
    quintptr service = 0, table = 0, controller = 0;
    if (!read(native.base, native.profile->serviceState, service) ||
        !read(service, 0, table) || table != native.base + native.profile->service ||
        !read(service, 0x48, controller)) return {};
    const auto timeline = linked(controller, 0x20);
    if (timeline && (!read(timeline, 0, table) || table != native.base + native.profile->timeline)) return {};
    const auto sequence = timeline ? linked(timeline, 0x110) : linked(controller, 0x28);
    if (!read(sequence, 0, table) || table != native.base + native.profile->sequence) return {};
    return reinterpret_cast<QObject *>(sequence);
}
} // namespace Unbound::WindowsNativeTimelineIdentity
