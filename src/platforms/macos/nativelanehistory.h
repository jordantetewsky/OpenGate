// SPDX-License-Identifier: MIT
#pragma once
#include "nativehistory.h"
#include "nativecolordocumenttypes.h"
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
        if (!replace || !qApp || QThread::currentThread() != qApp->thread()) return false;
        const auto bindings = historyBinding();
        if (!bindings) return false;
        auto state = std::make_shared<Change>(
            Change{std::move(before), std::move(after), std::move(replace)});
        const QString identifier = "OpenGateLanePaint";
        const QString label = QObject::tr("Lane Color");
        MacNativeHistory::HistoryCompound scope(*bindings);
        if (!scope.begin(identifier, label)) return false;
        if (!prepare(scope.nativeStack())) return false;
        MacNativeHistory::HistoryAction action(*bindings);
        if (!action.create(identifier, label, [state](MacNativeHistory::UiActUpdates &) noexcept {
                state->apply();
            })) return false;
        const bool committed = action.submit(scope.nativeStack()) && state->swaps == 1 && scope.commit();
        scope.finish();
        return committed && !scope.failed;
    }

  private:
    static std::optional<MacNativeHistory::Binding> historyBinding() {
        using namespace MacNativeColorDocumentTypes;
        const auto types = resolve();
        if (!types) return {};
        if (types->layout == Layout::Baseline) return MacNativeHistory::baseline(types->slide);
        if (types->layout == Layout::Beta21)
            return MacNativeHistory::Binding{types->slide, 0x10007026cULL, 0x1080f655cULL,
                0x102d081e4ULL, 0x11b4e9b60ULL, 0x10005b3f4ULL, 0x102d14760ULL, 0x1080f6454ULL,
                0x10309db54ULL, 0x102e60dd0ULL, 0x11be0a7c0ULL, 0x11b4e6318ULL, 0x11b4d0ab0ULL,
                0x100d69da8ULL, 0x1030a3b8cULL, 0x1030a3974ULL};
        return {};
    }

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
