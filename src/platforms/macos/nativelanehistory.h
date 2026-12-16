// SPDX-License-Identifier: MIT
#pragma once
#include "nativehistory.h"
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
        const auto &image = MacTimelineClipIdentity::verifiedImage();
        if (!image.valid || !replace || !qApp || QThread::currentThread() != qApp->thread()) return false;
        auto state = std::make_shared<Change>(
            Change{std::move(before), std::move(after), std::move(replace)});
        const QString identifier = "OpenGateLanePaint";
        const QString label = QObject::tr("Lane Color");
        MacNativeHistory::HistoryCompound scope(image.slide);
        if (!scope.begin(identifier, label)) return false;
        if (!prepare(scope.nativeStack())) return false;
        MacNativeHistory::HistoryAction action(image.slide);
        if (!action.create(identifier, label, [state](MacNativeHistory::UiActUpdates &) noexcept {
                state->apply();
            })) return false;
        const bool committed = action.submit(scope.nativeStack()) && state->swaps == 1 && scope.commit();
        scope.finish();
        return committed && !scope.failed;
    }

  private:
    struct Change {
        QByteArray expected, next;
        LaneColorMetadata::Replace replace;
        int swaps = 0;

        void apply() noexcept {
            try {
                if (replace(expected, next)) {
                    std::swap(expected, next);
                    ++swaps;
                    logEvent("lane-color.native-history", {{"swaps", swaps}});
                    return;
                }
                logEvent("lane-color.native-history.rejected", {{"swaps", swaps}});
            } catch (...) {}
        }
    };
};
} // namespace Unbound
