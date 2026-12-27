// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolorhistory.h"
#include "../../core/lanecolormetadata.h"
#include "../../core/diagnostics.h"
#include <memory>

namespace Unbound {
// Publish one timeline-bound metadata replacement through Resolve's Undo stack.
// The adapter supplies the compare-and-replace operation and refreshes its views.
class MacNativeLaneHistory {
  public:
    using Prepare = std::function<bool(void *)>;
    static bool submit(QByteArray before, QByteArray after, LaneColorMetadata::Replace replace,
                       const Prepare &prepare) {
        if (!replace || !prepare) return false;
        auto state = std::make_shared<Change>(
            Change{std::move(before), std::move(after), std::move(replace)});
        const QString identifier = "OpenGateLanePaint";
        const QString label = QObject::tr("Lane Color");
        return MacNativeColorHistory::submit(identifier,label,[state]{return state->apply();},prepare);
    }

  private:
    struct Change {
        QByteArray expected, next;
        LaneColorMetadata::Replace replace;
        int swaps = 0;

        bool apply() noexcept {
            try {
                if (replace(expected, next)) {
                    std::swap(expected, next);
                    ++swaps;
                    logEvent("lane-color.native-history", {{"swaps", swaps}});
                    return true;
                }
                logEvent("lane-color.native-history.rejected", {{"swaps", swaps}});
            } catch (...) {}
            return false;
        }
    };
};
} // namespace Unbound
