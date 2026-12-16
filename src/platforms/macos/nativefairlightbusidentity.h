// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QString>
#include <optional>

namespace Unbound::MacNativeFairlightBusIdentity {
// Fairlight maps FlexBus row kind 9 to channel kind 25. Its channel ID is
// used by the native mixer model independently of the bus name or display order.
inline constexpr qint32 channelKind = 25;

inline QString key(qint32 channel) {
    return QStringLiteral("fairlight-flexbus-") + QString::number(channel);
}

inline std::optional<qint32> fromKey(const QString &value) {
    const QString prefix = QStringLiteral("fairlight-flexbus-");
    if (!value.startsWith(prefix)) return {};
    bool ok = false;
    const auto channel = value.mid(prefix.size()).toInt(&ok);
    if (!ok || channel < 0 || value != key(channel)) return {};
    return channel;
}

inline std::optional<qint32> fromTrack(std::uintptr_t track, std::uintptr_t slide) {
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t table = 0, kindGetter = 0, channelGetter = 0;
    // The native wrapper getters also follow a linked bus object when the row
    // does not itself own the FlexBus channel fields.
    if (!copyMemory(track, &table, sizeof(table)) || table != slide + 0x1bf46f0 ||
        !copyMemory(table + 0x1c0, &kindGetter, sizeof(kindGetter)) || kindGetter != slide + 0xc6186c ||
        !copyMemory(table + 0x398, &channelGetter, sizeof(channelGetter)) || channelGetter != slide + 0xc61628)
        return {};
    const auto nativeKind = reinterpret_cast<int (*)(std::uintptr_t)>(kindGetter)(track);
    if (nativeKind != 9) return {};
    const auto channel = reinterpret_cast<int (*)(std::uintptr_t)>(channelGetter)(track);
    if (channel < 0) return {};
    return channel;
}
} // namespace Unbound::MacNativeFairlightBusIdentity
