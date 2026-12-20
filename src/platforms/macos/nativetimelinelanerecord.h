// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolordocumenttypes.h"
#include "nativecolormetadata.h"
#include <QApplication>
#include <QMetaProperty>
#include <QPointer>
#include <QThread>
#include <QUuid>
#include <functional>
#include <map>
#include <optional>

namespace Unbound::MacNativeTimelineLaneRecord {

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

inline std::optional<MacNativeColorMetadata::Functions> writableMetadata(
    const MacNativeColorDocumentTypes::Types &types) {
    using MacNativeColorDocumentTypes::Layout;
    if (types.layout == Layout::Baseline)
        return MacNativeColorMetadata::baseline(types.slide, MacNativeColorMetadata::Map::ThirdParty);
    if (types.layout == Layout::Beta21)
        return MacNativeColorMetadata::Functions{types.slide, 0x1001591a8ULL, 0x1001593c0ULL,
            0x100127144ULL, 0x11b976ec8ULL, 0x100127234ULL, 0x1001270fcULL,
            0x100e3ecb8ULL, 0x100126908ULL, 0x30};
    if (types.layout == Layout::Studio2121)
        return MacNativeColorMetadata::Functions{types.slide, 0x10015a314ULL, 0x10015a52cULL,
            0x100127b74ULL, 0x11d989720ULL, 0x100127c64ULL, 0x100127b2cULL,
            0x100e7f3c4ULL, 0x100127338ULL, 0x30};
    if (types.layout == Layout::Studio2122)
        return MacNativeColorMetadata::Functions{types.slide, 0x10015b854ULL, 0x10015ba6cULL,
            0x1001290b4ULL, 0x11d9bd7a0ULL, 0x1001291a4ULL, 0x10012906cULL,
            0x100e81a08ULL, 0x100128878ULL, 0x30};
    if (types.layout == Layout::Studio20)
        return MacNativeColorMetadata::Functions{types.slide, 0x100168c30ULL, 0x100168e40ULL,
            0x100131244ULL, 0x11d1a8c88ULL, 0x10013137cULL, 0x1001311fcULL,
            0x101291af0ULL, 0x1001309b8ULL, 0x30};
    if (types.layout == Layout::Studio2100)
        return MacNativeColorMetadata::Functions{types.slide, 0x1001591c0ULL, 0x1001593d8ULL,
            0x100127064ULL, 0x11baeca70ULL, 0x100127154ULL, 0x10012701cULL,
            0x100e4b89cULL, 0x100126828ULL, 0x30};
    return {};
}

inline bool canEdit() {
    const auto types = MacNativeColorDocumentTypes::resolve();
    return types && writableMetadata(*types).has_value();
}

// The document sequence owns the timeline record across Resolve pages.
// A page adapter supplies the sequence and the lifetime check for its route.
inline std::optional<Identity> inspect(const QPointer<QObject> &sequenceObject, QString &status,
                                      const std::function<bool()> &sequenceIsCurrent,
                                      Change *change = nullptr, void *prepareStack = nullptr) {
    status = "sequence-unavailable";
    if (!qApp || QThread::currentThread() != qApp->thread() || !sequenceObject || !sequenceIsCurrent)
        return {};
    const auto types = MacNativeColorDocumentTypes::resolve();
    if (!types) return {};
    const auto writeFunctions = writableMetadata(*types);
    if (!writeFunctions) {
        status = "timeline-native-write-unavailable";
        return {};
    }

    const auto read = [](std::uintptr_t base, std::size_t offset, auto &value) {
        return base && offset <= std::numeric_limits<std::uintptr_t>::max() - base &&
            MacNativeImageVerification::copyMemory(base + offset, &value, sizeof(value));
    };
    const auto is = [&](std::uintptr_t object, std::uintptr_t expectedType) {
        std::uintptr_t type = 0;
        return read(object, 0, type) && type == types->slide + expectedType;
    };
    const auto related = [&](std::uintptr_t owner, std::size_t offset) -> std::uintptr_t {
        std::uintptr_t handle = 0, target = 0;
        quint8 flags = 1;
        return read(owner, offset, handle) && read(handle, 0x20, flags) &&
               !(flags & types->expiredMask) && read(handle, 0, target) ? target : 0;
    };

    constexpr std::size_t timelineMediaLink = 0x110; // Sm2Timeline::MpTimelineClip
    const auto sequence = std::uintptr_t(sequenceObject.data());
    if (!is(sequence, types->sequenceVtable) || !sequenceIsCurrent())
        return {};
    const auto timeline = related(sequence, 0x1e0); // Sm2Sequence::Parent
    status = "timeline-unavailable";
    if (!is(timeline, types->timelineVtable) || related(timeline, 0x118) != sequence) return {};
    const auto media = related(timeline, timelineMediaLink);
    status = "media-pool-item-unavailable";
    if (!media) return {};
    status = "media-pool-item-type-unsupported";
    if (!is(media, types->timelineItemVtable)) return {};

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
        return sequenceObject && mediaObject && sequenceIsCurrent() &&
               related(sequence, 0x1e0) == timeline && related(timeline, 0x118) == sequence &&
               related(timeline, timelineMediaLink) == media && is(media, types->timelineItemVtable);
    };
    Identity result{identifier(sequenceObject, "UniqueSequenceId"),
                    identifier(mediaObject, "UniqueMediaPoolItemId"), {}};
    status = "timeline-owner-identity-unavailable";
    if (!ownerIsCurrent() || result.sequenceId.isEmpty() || result.mediaPoolItemId.isEmpty())
        return {};

    // Resolve's GetThirdPartyMetadata and its native history action both use
    // this accessor. It can load the item's blob before returning its metadata.
    // Its process-wide empty fallback must never serve as a timeline record.
    constexpr std::size_t blobMetadata = 0x258;
    std::uintptr_t accessor = 0;
    status = "media-pool-metadata-accessor-unavailable";
    if (!read(types->slide + types->timelineItemVtable, types->metadataAccessorSlot, accessor) ||
        accessor != types->slide + types->metadataAccessor ||
        QMetaType::sizeOf(QMetaType::type("BtString")) != 56) return result;
    using MetadataAccessor = void *(*)(void *);
    const auto metadata = std::uintptr_t(
        reinterpret_cast<MetadataAccessor>(accessor)(mediaObject.data()));
    const auto blob = ownerIsCurrent() ? related(media, types->itemBlobOffset) : 0;
    if (metadata == types->slide + types->emptyMetadata && !blob && ownerIsCurrent()) {
        status = "media-pool-metadata-uninitialized";
        if (types->prepareMetadataWrite && prepareStack && change && change->mediaPoolItemId == result.mediaPoolItemId &&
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
            const bool submitted = reinterpret_cast<Submit>(types->slide + types->prepareMetadataWrite)(
                prepareStack, &items, &noFields);
            if (submitted) return inspect(sequenceObject, status, sequenceIsCurrent);
            status = "media-pool-metadata-preparation-rejected";
        } else if (!change) {
            result.manifest = QByteArray{};
        }
        return result;
    }
    const auto recordIsCurrent = [&] {
        return ownerIsCurrent() && blob && related(media, types->itemBlobOffset) == blob &&
               metadata == blob + blobMetadata && is(metadata, types->metadataVtable);
    };
    status = "media-pool-metadata-unavailable";
    if (metadata && metadata != types->slide + types->emptyMetadata && recordIsCurrent()) {
        status = "media-pool-metadata-read-failed";
        constexpr char key[] = "com.cinewaltz.opengate.lane-color.v1";
        constexpr int limit = 256 * 1024;
        const auto reader = MacNativeImageVerification::copyMemory;
        const auto value = MacNativeColorMetadata::get(*writeFunctions, metadata, key, limit,
                                                      reader, recordIsCurrent);
        if (value.valid) {
            result.manifest = value.bytes;
            status = value.present ? "manifest-read" : "manifest-absent";
            if (change && !prepareStack && result.mediaPoolItemId == change->mediaPoolItemId &&
                value.bytes == change->expected) {
                const MacNativeColorMetadata::Value next{true, !change->next.isEmpty(), change->next};
                change->applied = MacNativeColorMetadata::replace(*writeFunctions, metadata, key, limit,
                                                                  reader, recordIsCurrent, value, next);
            }
        }
    }
    return result;
}

// Some page adapters start with a verified document track. Keep its sequence
// relationship live across the same read or native history preparation.
inline QPointer<QObject> sequenceForTrack(const QPointer<QObject> &track) {
    if (!track || !qApp || QThread::currentThread() != qApp->thread()) return {};
    const auto types = MacNativeColorDocumentTypes::resolve();
    if (!types) return {};
    using MacNativeImageVerification::copyMemory;
    const auto address = std::uintptr_t(track.data());
    std::uintptr_t type = 0, handle = 0, sequence = 0;
    quint8 flags = 1;
    if (!copyMemory(address, &type, sizeof(type)) ||
        type != types->slide + types->trackVtable ||
        !copyMemory(address + types->trackSequenceOffset, &handle, sizeof(handle)) || !handle ||
        !copyMemory(handle + 0x20, &flags, sizeof(flags)) || (flags & types->expiredMask) ||
        !copyMemory(handle, &sequence, sizeof(sequence)) ||
        !copyMemory(sequence, &type, sizeof(type)) ||
        type != types->slide + types->sequenceVtable) return {};
    return reinterpret_cast<QObject *>(sequence);
}

inline std::optional<Identity> inspectTrack(const QPointer<QObject> &track, QString &status) {
    const auto sequence = sequenceForTrack(track);
    if (!sequence) {
        status = track ? "sequence-unavailable" : "track-unavailable";
        return {};
    }
    return inspect(sequence, status, [&] { return sequenceForTrack(track) == sequence; });
}

} // namespace Unbound::MacNativeTimelineLaneRecord
