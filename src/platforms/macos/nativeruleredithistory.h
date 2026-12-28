// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkertext.h"
#include "nativehistory.h"
#include "../../core/rulermarkerpersistence.h"
#include "../../core/diagnostics.h"

namespace Unbound {
// The caller owns a retained Resolve edit compound. Add one reversible
// metadata action only if that edit actually changed ruler membership.
class NativeRulerEditHistory : public QObject {
public:
    explicit NativeRulerEditHistory(RulerMarkerPersistence &persistence):persistence(persistence) {}
    bool active() const {return !inFlight.expired();}
    std::function<bool()> capture(const QString &timeline,std::uintptr_t transaction,std::uintptr_t compound) {
        if(timeline.isEmpty() || !transaction || !compound || active())return {};
        const auto types=MacNativeColorDocumentTypes::resolve();
        if(!types || types->layout!=MacNativeColorDocumentTypes::Layout::Baseline)return {};
        const auto binding=MacNativeHistory::baseline(types->slide);
        const auto before=NativeEditMarkerText{}.snapshot();
        if(!before || before->isEmpty() || !persistence.reconcile(timeline,before))return {};
        auto lease=std::make_shared<bool>(true);
        inFlight=lease;
        return [owner=QPointer<NativeRulerEditHistory>(this),timeline,transaction,compound,binding,before,lease]{
            if(!owner || !*lease)return false;
            *lease=false;
            return owner->complete(timeline,transaction,compound,binding,*before);
        };
    }
private:
    RulerMarkerPersistence &persistence;
    std::weak_ptr<bool> inFlight;
    bool complete(const QString &timeline,std::uintptr_t transaction,std::uintptr_t compound,
                  const MacNativeHistory::Binding &binding,const RulerMarkerChanges::Snapshot &before) {
        if(timeline!=MacNativeMarkerIdentity::timeline())return false;
        const auto after=NativeEditMarkerText{}.snapshot();
        if(!after)return false;
        const auto change=RulerMarkerChanges::compare(before,*after);
        if(change.ambiguous)return false;
        if(change.empty())return true;
        auto *stack=MacNativeHistory::verifiedStack(binding);
        std::uintptr_t fields[2]{};
        if(!stack || !MacNativeImageVerification::copyMemory(transaction,fields,sizeof(fields)) ||
           fields[0]!=quintptr(stack) || fields[1]!=compound)return false;
        auto edit=std::make_shared<RulerMarkerPersistence::Transaction>();
        edit->timeline=timeline;
        edit->before=before;
        edit->after=*after;
        MacNativeHistory::HistoryAction action(binding);
        auto swap=[owner=QPointer<NativeRulerEditHistory>(this),edit](MacNativeHistory::UiActUpdates &) noexcept {
            try {
                if(owner && edit->timeline==MacNativeMarkerIdentity::timeline())
                    owner->persistence.swap(*edit);
            } catch(...) {}
        };
        const bool saved=action.create("OpenGateRulerTrim","Move Marker Metadata",swap) &&
                         action.submit(stack) && edit->applied;
        logEvent("marker-history.trim",{{"saved",saved}});
        return saved;
    }
};
}
