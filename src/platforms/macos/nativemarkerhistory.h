// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolorhistory.h"
#include "nativeeditmarkertext.h"
#include "../../core/diagnostics.h"

namespace Unbound {
class MacNativeMarkerHistory {
public:
    static void attach(QObject *owner,MarkerPaintStore &store) {
        store.history=[guard=QPointer<QObject>(owner),&store](const MarkerAnchor &anchor,
                MarkerPaintStore::Snapshot before,MarkerPaintStore::Snapshot after,const QString &label) {
            if(!guard || anchor.timeline!=MacNativeMarkerIdentity::timeline())return false;
            if(!colorHistoryBinding())return store.replace(anchor,before,after);
            const auto sequence=MacNativeActiveTimeline::sequence();
            const auto swap=[guard,sequence,binding=store.historyAnchor(anchor),&store,before=std::move(before),after=std::move(after)]() mutable {
                const auto &anchor=*binding;
                if(!guard || !sequence || sequence!=MacNativeActiveTimeline::sequence() ||
                   anchor.timeline!=MacNativeMarkerIdentity::timeline())return false;
                if(anchor.clip.isEmpty()) {
                    const NativeEditMarkerText source;
                    const auto marker=source.atFrame(anchor.frame);
                    if(source.available() && !marker)return false;
                    if(marker && after && after->verifiedNative && after->native!="Unknown" &&
                       !marker->color.isEmpty() && marker->color!=after->native)return false;
                }
                if(!store.replace(anchor,before,after))return false;
                std::swap(before,after);
                return true;
            };
            const bool saved=MacNativeColorHistory::submit("OpenGateMarkerPaint",label,swap);
            logEvent("marker-color.native-history",{{"saved",saved},{"frame",double(anchor.frame)},{"label",label}});
            return saved;
        };
    }
};
}
