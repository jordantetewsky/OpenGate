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
    struct Position {
        qint32 frame;
        double fraction=0;
        bool operator<(const Position &other) const {return frame<other.frame;}
    };
    using Positions=std::set<Position>;
public:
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
        const auto before=NativeEditMarkerText{}.rulerFrames();
        if(!handle || !before || !RulerMarkerSelection::canMove(*before,frames,delta))return false;
        static_assert(sizeof(Position)==16 && sizeof(Positions)==24,"Resolve ARM64 ruler layout");
        Positions positions;
        for(auto frame:frames)positions.insert({qint32(frame)});
        Position offset{qint32(delta)};
        using Move=bool (*)(const std::uintptr_t *,const Positions *,Position *,Position,bool);
        const auto native=reinterpret_cast<Move>(types->slide+0x1053cacc4ULL);
        if(!native(&handle,&positions,&offset,Position{},true) || offset.frame!=delta || offset.fraction!=0)return false;
        auto expected=*before;
        expected.subtract(frames);
        for(auto frame:frames)expected.insert(frame+delta);
        return timeline==MacNativeMarkerIdentity::timeline() && NativeEditMarkerText{}.rulerFrames()==expected;
    }
};
}
