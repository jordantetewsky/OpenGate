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
    std::uintptr_t table = 0;
    quint8 flexBus = 0;
    qint32 channel = -1;
    // The checked FlexBus row getter returns member 0xa4 directly.
    if (!copyMemory(track, &table, sizeof(table)) || table != slide + 0x1bf46f0 ||
        !copyMemory(track + 0x1e0, &flexBus, sizeof(flexBus)) || flexBus != 1 ||
        !copyMemory(track + 0xa4, &channel, sizeof(channel)) || channel < 0) return {};
    return channel;
}
} // namespace Unbound::MacNativeFairlightBusIdentity
