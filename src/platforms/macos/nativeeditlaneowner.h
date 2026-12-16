// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"
#include "nativecolormetadata.h"
#include <map>
#include <optional>

namespace Unbound::MacNativeEditLaneOwner {

struct Identity {
    QString sequenceId;
    QString mediaPoolItemId;
    std::optional<QByteArray> manifest;
};

struct Change {
    const QString &mediaPoolItemId;
    const QByteArray &expected;
    const QByteArray &next;
    bool applied = false;
};

// Follow the native relationships from the track to the Media Pool record
// that owns the manifest. Verify the exact image, GUI thread and document
// relationships before reading an identity from the record.
inline std::optional<Identity> inspect(const QPointer<QObject> &track, QString &status,
                                      Change *change = nullptr, void *prepareStack = nullptr) {
    status = "track-unavailable";
    if (!qApp || QThread::currentThread() != qApp->thread() || !track) return {};
    const auto &image = MacNativeImageVerification::supportedImage();
    if (!image.valid) return {};

    const auto read = [](std::uintptr_t base, std::size_t offset, auto &value) {
        return base && offset <= std::numeric_limits<std::uintptr_t>::max() - base &&
            MacNativeImageVerification::copyMemory(base + offset, &value, sizeof(value));
    };
    const auto is = [&](std::uintptr_t object, std::uintptr_t expectedType) {
        std::uintptr_t type = 0;
        return read(object, 0, type) && type == image.slide + expectedType;
    };
    const auto related = [&](std::uintptr_t owner, std::size_t offset) -> std::uintptr_t {
        std::uintptr_t handle = 0, target = 0;
        quint8 flags = 1;
        return read(owner, offset, handle) && read(handle, 0x20, flags) &&
               !(flags & 1) && read(handle, 0, target) ? target : 0;
    };

    constexpr std::uintptr_t sequenceVtable = 0x11d2d7080ULL;
    constexpr std::uintptr_t timelineVtable = 0x11d2da0c8ULL;
    constexpr std::uintptr_t mediaPoolItemVtable = 0x11d2d5710ULL;
    constexpr std::size_t timelineMediaLink = 0x110; // Sm2Timeline::MpTimelineClip
    const auto trackAddress = std::uintptr_t(track.data());
    if (!is(trackAddress, MacNativeEditTrackIdentity::trackVtable)) return {};
    const auto sequence = related(trackAddress, 0x158); // Sm2TiTrack::Sequence
    status = "sequence-unavailable";
    if (!is(sequence, sequenceVtable)) return {};
    const auto timeline = related(sequence, 0x1e0); // Sm2Sequence::Parent
    status = "timeline-unavailable";
    if (!is(timeline, timelineVtable) || related(timeline, 0x118) != sequence) return {};
    const auto media = related(timeline, timelineMediaLink);
    status = "media-pool-item-unavailable";
    if (!media) return {};
    status = "media-pool-item-type-unsupported";
    if (!is(media, mediaPoolItemVtable)) return {};

    const QPointer<QObject> sequenceObject = reinterpret_cast<QObject *>(sequence);
    const QPointer<QObject> mediaObject = reinterpret_cast<QObject *>(media);
    const auto identifier = [](const QPointer<QObject> &object, const char *name) -> QString {
        if (!object) return {};
        const auto meta = object->metaObject();
        const int index = meta->indexOfProperty(name);
        if (index < 0) return {};
        const auto property = meta->property(index);
        if (!property.isReadable() || property.userType() != QMetaType::QString) return {};
        const QUuid id(property.read(object).toString());
        return object && !id.isNull() ? id.toString(QUuid::WithoutBraces) : QString{};
    };
    const auto ownerIsCurrent = [&] {
        return track && sequenceObject && mediaObject && related(trackAddress, 0x158) == sequence &&
               related(sequence, 0x1e0) == timeline && related(timeline, 0x118) == sequence &&
               related(timeline, timelineMediaLink) == media && is(media, mediaPoolItemVtable);
    };
    Identity result{identifier(sequenceObject, "UniqueSequenceId"),
                    identifier(mediaObject, "UniqueMediaPoolItemId"), {}};
    status = "timeline-owner-identity-unavailable";
    if (!ownerIsCurrent() || result.sequenceId.isEmpty() || result.mediaPoolItemId.isEmpty())
        return {};

    // Resolve's GetThirdPartyMetadata and its native history action both use
    // this accessor. It can load the item's blob before returning its metadata.
    // Its process-wide empty fallback must never serve as a timeline record.
    constexpr std::size_t metadataAccessorSlot = 0x400;
    constexpr std::uintptr_t metadataAccessor = 0x1007bdcc8ULL;
    constexpr std::uintptr_t emptyMetadata = 0x11d8b4b28ULL;
    constexpr std::uintptr_t metadataVtable = 0x11d2ba650ULL;
    constexpr std::size_t itemBlobLink = 0x258;
    constexpr std::size_t blobMetadata = 0x258;
    std::uintptr_t accessor = 0;
    status = "media-pool-metadata-accessor-unavailable";
    if (!read(image.slide + mediaPoolItemVtable, metadataAccessorSlot, accessor) ||
        accessor != image.slide + metadataAccessor ||
        QMetaType::sizeOf(QMetaType::type("BtString")) != 56) return result;
    using MetadataAccessor = void *(*)(void *);
    const auto metadata = std::uintptr_t(
        reinterpret_cast<MetadataAccessor>(accessor)(mediaObject.data()));
    const auto blob = ownerIsCurrent() ? related(media, itemBlobLink) : 0;
    if (metadata == image.slide + emptyMetadata && !blob && ownerIsCurrent()) {
        status = "media-pool-metadata-uninitialized";
        if (prepareStack && change && change->mediaPoolItemId == result.mediaPoolItemId &&
            change->expected.isEmpty() && !change->next.isEmpty()) {
            // Submit the SDK's metadata action with no fields to change. Its
            // writable-item preparation belongs to the caller's Undo compound.
            std::uintptr_t handle = 0;
            if (!read(timeline, timelineMediaLink, handle) || !ownerIsCurrent()) return result;
            struct ItemRange { const std::uintptr_t *begin, *end, *capacity; };
            const ItemRange items{&handle, &handle + 1, &handle + 1};
            const std::map<QString, QString> noFields;
            static_assert(sizeof(noFields) == 24, "Exact-image libc++ tree ABI required");
            using Submit = bool (*)(void *, const ItemRange *, const void *);
            const bool submitted = reinterpret_cast<Submit>(image.slide + 0x10410cd44ULL)(
                prepareStack, &items, &noFields);
            if (submitted) return inspect(track, status);
            status = "media-pool-metadata-preparation-rejected";
        } else if (!change) {
            result.manifest = QByteArray{};
        }
        return result;
    }
    const auto recordIsCurrent = [&] {
        return ownerIsCurrent() && blob && related(media, itemBlobLink) == blob &&
               metadata == blob + blobMetadata && is(metadata, metadataVtable);
    };
    status = "media-pool-metadata-unavailable";
    if (metadata && metadata != image.slide + emptyMetadata && recordIsCurrent()) {
        status = "media-pool-metadata-read-failed";
        constexpr char key[] = "com.cinewaltz.opengate.lane-color.v1";
        constexpr int limit = 256 * 1024;
        constexpr auto map = MacNativeColorMetadata::Map::ThirdParty;
        const auto reader = MacNativeImageVerification::copyMemory;
        const auto value = MacNativeColorMetadata::get(image.slide, metadata, key, limit,
                                                        reader, recordIsCurrent, map);
        if (value.valid) {
            result.manifest = value.bytes;
            status = value.present ? "manifest-read" : "manifest-absent";
            if (change && !prepareStack && result.mediaPoolItemId == change->mediaPoolItemId &&
                value.bytes == change->expected) {
                const MacNativeColorMetadata::Value next{true, !change->next.isEmpty(), change->next};
                change->applied = MacNativeColorMetadata::replace(image.slide, metadata, key, limit,
                                                                  reader, recordIsCurrent, value, next, map);
            }
        }
    }
    return result;
}

} // namespace Unbound::MacNativeEditLaneOwner
