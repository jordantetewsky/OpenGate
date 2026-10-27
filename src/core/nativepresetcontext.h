// SPDX-License-Identifier: MIT
#pragma once
#include <QString>

namespace Unbound {
// Classifies native preset owners that cannot handle input in the current context.
// Unknown owners remain conflicts; this does not dispatch or consume input.
inline bool nativePresetOwnerInactiveOnEdit(const QString &owner) {
    return owner.startsWith("FairlightTimeline.");
}
}
