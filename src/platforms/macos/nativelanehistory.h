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
        if (types->layout == Layout::Studio2121)
            return MacNativeHistory::Binding{types->slide, 0x10006d2c0ULL, 0x108616cfcULL,
                0x102db6d14ULL, 0x11d4bb818ULL, 0x100058bc8ULL, 0x102dc39d8ULL, 0x108616be8ULL,
                0x10315cb18ULL, 0x102f14e50ULL, 0x11de22c38ULL, 0x11d4b7ea8ULL, 0x11d4a2580ULL,
                0x100da8800ULL, 0x103162880ULL, 0x103162668ULL};
        if (types->layout == Layout::Studio2122)
            return MacNativeHistory::Binding{types->slide, 0x10006e2c0ULL, 0x1086479e8ULL,
                0x102dc2f7cULL, 0x11d4efb38ULL, 0x100059bc8ULL, 0x102dcfc40ULL, 0x1086478d4ULL,
                0x103168e38ULL, 0x102f210b8ULL, 0x11de56e48ULL, 0x11d4ec1c8ULL, 0x11d4d68a0ULL,
                0x100daacc4ULL, 0x10316eba0ULL, 0x10316e988ULL};
        if (types->layout == Layout::Studio20)
            return MacNativeHistory::Binding{types->slide, 0x100117ec8ULL, 0x109e5d738ULL,
                0x103c25964ULL, 0x11cdf2d80ULL, 0x100059534ULL, 0x103c31510ULL, 0x109e5d630ULL,
                0x104195ce4ULL, 0x103e32ab8ULL, 0x11d96fae0ULL, 0x11cdefee0ULL, 0x11cdda298ULL,
                0x101169430ULL, 0x10419bd10ULL, 0x10419baf0ULL};
        if (types->layout == Layout::Studio2100)
            return MacNativeHistory::Binding{types->slide, 0x10006eec8ULL, 0x10818789cULL,
                0x102d1c778ULL, 0x11b656b08ULL, 0x10005a7f8ULL, 0x102d28c78ULL, 0x108187794ULL,
                0x1030b8c58ULL, 0x102e7663cULL, 0x11bf80c18ULL, 0x11b6532a8ULL, 0x11b63da40ULL,
                0x100d786b0ULL, 0x1030bec90ULL, 0x1030bea78ULL};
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
