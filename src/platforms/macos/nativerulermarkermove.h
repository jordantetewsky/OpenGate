// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkertext.h"
#include "nativecolorhistory.h"
#include "../../core/rulermarkerselection.h"
#include <set>

namespace Unbound {
// The 21.1.1 Edit ruler passes a weak sequence, an ordered set of frame
// positions, a mutable displacement and a zero duration change. Resolve
// supplies the native marker actions and retains the complete tag payload.
class NativeRulerMarkerMove {
    using Position=NativeEditMarkerText::Position;
    using Positions=std::set<Position>;
public:
    struct MovePlan {
        Positions sources;
        NativeEditMarkerText::Positions expected;
    };
    static std::optional<MovePlan> plan(const NativeEditMarkerText::Positions &before,
                                        const QSet<qint64> &frames,qint64 delta) {
        if(!RulerMarkerSelection::canMove(NativeEditMarkerText::frames(before),frames,delta))return {};
        MovePlan result{{},before};
        for(auto frame:frames) {
            result.sources.insert({qint32(frame),before.value(frame)});
            result.expected.remove(frame);
        }
        for(auto source:result.sources)result.expected.insert(source.frame+delta,source.fraction);
        return result;
    }
    static std::optional<MacNativeHistory::Binding> binding() {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline)return {};
        return MacNativeHistory::baseline(types->slide);
    }
    static bool move(const QString &timeline,const QSet<qint64> &frames,qint64 delta) {
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline ||
           timeline.isEmpty() || timeline!=MacNativeMarkerIdentity::timeline())return false;
        const auto handle=MacNativeActiveTimeline::sequenceHandle(*types);
        const auto before=NativeEditMarkerText{}.positions();
        if(!handle || !before)return false;
        const auto movement=plan(*before,frames,delta);
        if(!movement)return false;
        static_assert(sizeof(Position)==16 && sizeof(Positions)==24,"Resolve ARM64 ruler layout");
        Position offset{qint32(delta)};
        using Move=bool (*)(const std::uintptr_t *,const Positions *,Position *,Position,bool);
        const auto native=reinterpret_cast<Move>(types->slide+0x1053cacc4ULL);
        if(!native(&handle,&movement->sources,&offset,Position{},true) || offset.frame!=delta || offset.fraction!=0)return false;
        return timeline==MacNativeMarkerIdentity::timeline() && NativeEditMarkerText{}.positions()==movement->expected;
    }
};
}
