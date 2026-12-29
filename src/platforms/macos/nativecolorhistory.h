// SPDX-License-Identifier: MIT
#pragma once
#include "nativehistory.h"
#include "nativecolordocumenttypes.h"
#include <memory>

namespace Unbound {
// Clip and track metadata changes share Resolve's native Undo stack.
inline std::optional<MacNativeHistory::Binding> colorHistoryBinding() {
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
    if (types->layout == Layout::Studio2104)
        return MacNativeHistory::Binding{types->slide, 0x10006eec8, 0x10819d688, 0x102cffa0c,
            0x11b66d1b0, 0x10005a7f8, 0x102d0bf0c, 0x10819d580, 0x10309c21c,
            0x102e59988, 0x11bf95c98, 0x11b669950, 0x11b6540e8, 0x100d7c1f0, 0x1030a2254, 0x1030a203c};
    if (types->layout == Layout::Studio2120)
        return MacNativeHistory::Binding{types->slide, 0x10006d298, 0x1085f7db8, 0x102daf298,
            0x11d4b9548, 0x100058bc8, 0x102dbbf5c, 0x1085f7ca4, 0x103154fd0,
            0x102f0d314, 0x11de226f8, 0x11d4b5bd8, 0x11d4a02b0, 0x100da7d94, 0x10315ad38, 0x10315ab20};
    return {};
}

// A synchronous native compound owns the callback for its entire Undo/Redo
// lifetime. Both lane and marker edits use the same verified submission path.
class MacNativeColorHistory {
public:
    using Prepare=std::function<bool(void *)>;
    static bool submit(const QString &id,const QString &label,std::function<bool()> swap,
                       const Prepare &prepare={}) {
        if(!swap || !qApp || QThread::currentThread()!=qApp->thread())return false;
        const auto bindings=colorHistoryBinding();
        if(!bindings)return false;
        MacNativeHistory::HistoryCompound scope(*bindings);
        if(!scope.begin(id,label) || (prepare && !prepare(scope.nativeStack())))return false;
        auto swaps=std::make_shared<int>(0);
        MacNativeHistory::HistoryAction action(*bindings);
        if(!action.create(id,label,[swap=std::move(swap),swaps](MacNativeHistory::UiActUpdates &) noexcept {
            try {
                if(swap())++*swaps;
            } catch(...) {}
        }))return false;
        const bool committed=action.submit(scope.nativeStack()) && *swaps==1 && scope.commit();
        scope.finish();
        return committed && !scope.failed;
    }
};
} // namespace Unbound
