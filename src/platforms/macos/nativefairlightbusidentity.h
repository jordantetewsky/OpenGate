// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QPair>
#include <QString>
#include <optional>

namespace Unbound::MacNativeFairlightBusIdentity {
// The native mixer identifies each strip by DSP channel kind and channel ID.
using Channel = QPair<qint32, qint32>;
inline constexpr qint32 flexBusKind = 25;

inline QString key(Channel channel) {
    if (channel.first == flexBusKind)
        return QStringLiteral("fairlight-flexbus-") + QString::number(channel.second);
    return QStringLiteral("fairlight-bus-%1-%2").arg(channel.first).arg(channel.second);
}

inline bool isBusKind(qint32 kind) {
    switch (kind) {
    case 1: case 3: case 5: case 6: case 7: case flexBusKind:
        return true;
    default:
        return false;
    }
}

inline std::optional<Channel> fromKey(const QString &value) {
    const QString flexPrefix = QStringLiteral("fairlight-flexbus-");
    const QString busPrefix = QStringLiteral("fairlight-bus-");
    const auto separator = value.lastIndexOf(QLatin1Char('-'));
    if (separator < 0) return {};
    bool kindOk = true;
    qint32 kind = flexBusKind;
    if (!value.startsWith(flexPrefix)) {
        if (!value.startsWith(busPrefix) || separator < busPrefix.size()) return {};
        kind = value.mid(busPrefix.size(), separator - busPrefix.size()).toInt(&kindOk);
    }
    bool idOk = false;
    const auto id = value.mid(separator + 1).toInt(&idOk);
    const Channel channel{kind, id};
    if (!kindOk || !idOk || id < 0 || !isBusKind(kind) || value != key(channel)) return {};
    return channel;
}

inline std::optional<Channel> fromTrack(std::uintptr_t track, std::uintptr_t slide) {
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t table = 0, kindGetter = 0, channelGetter = 0;
    if (!copyMemory(track, &table, sizeof(table))) return {};
    const bool groupTrack = table == slide + 0x1bf46f0;
    if (!groupTrack && table != slide + 0x1bf17f0) return {};
    const auto expectedKind = slide + (groupTrack ? 0xc6186c : 0xc17c88);
    const auto expectedId = slide + (groupTrack ? 0xc61628 : 0xc17cb0);
    if (!copyMemory(table + 0x1c0, &kindGetter, sizeof(kindGetter)) || kindGetter != expectedKind ||
        !copyMemory(table + 0x398, &channelGetter, sizeof(channelGetter)) || channelGetter != expectedId)
        return {};
    using Getter = int (*)(std::uintptr_t);
    const auto rowKind = reinterpret_cast<Getter>(kindGetter)(track);
    if (groupTrack && rowKind != 9) return {};
    // This is the same conversion that Resolve's lane renderer uses before
    // looking up the DSP channel. Rows with other kinds are handled elsewhere.
    const auto kind = reinterpret_cast<int (*)(int)>(slide + 0xddcce8)(rowKind);
    if (!isBusKind(kind)) return {};
    const auto id = reinterpret_cast<Getter>(channelGetter)(track);
    if (id < 0) return {};
    return Channel{kind, id};
}
} // namespace Unbound::MacNativeFairlightBusIdentity
