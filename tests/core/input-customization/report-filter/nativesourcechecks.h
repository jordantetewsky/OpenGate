// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"
#include <stdexcept>
namespace ReportFilterTests {
inline void nativeSourceChecks() {
    using Source=Unbound::SpeedEditorNativeSource;
    Filter filter;filter.connect(1);
    filter.publish({{3,30,Filter::Role::Mode},{17,170,Filter::Role::Actions,true},
                    {49,490,Filter::Role::Actions,false,true}});
    int reads=0;Source decision{31,true,false};bool initial=false;
    const Source::Reader reader=[&](std::uint16_t,Source::Observation observation){++reads;initial=observation==Source::Observation::Initial;return decision;};
    send(filter,buttons());send(filter,buttons({3}));send(filter,buttons());
    auto batch=send(filter,buttons({31}),1,reader);
    check(reads==1 && !initial && batch.unchanged && !filter.nativeHeld(1),
        "verified native suppression preserves raw forwarding without inventing native held ownership");
    check(send(filter,wheel()).events[0].token==30 && filter.activeCustomMode(1)==3,
        "native-suppressed key cannot suspend the selected custom dial mode");
    decision={31,true,true};send(filter,buttons({31}),1,reader);
    check(reads==1 && !filter.nativeHeld(1),"native gate changes do not rewrite an existing physical episode");
    send(filter,buttons());send(filter,buttons({31}),1,reader);
    check(reads==2 && filter.nativeHeld(1) && send(filter,wheel()).unchanged,
        "fresh press captures native eligibility and yields wheel to actual native ownership");
    send(filter,buttons());decision={67,true,true};
    batch=send(filter,buttons({17}),1,reader);
    const auto down=batch.events[0];
    check(down.nativeSource.valid && down.nativeSource.entered && down.nativeSource.logicalKey==67 && !batch.unchanged,
        "owned physical key stores its native logical identity without leaking raw native input");
    decision={17,true,false};batch=send(filter,wheel(),1,reader);
    check(batch.events[0].nativeSource.logicalKey==67 && reads==3,
        "held wheel uses the same immutable native source decision as its press");
    batch=send(filter,buttons(),1,reader);
    check(batch.events[0].nativeSource.logicalKey==67 && batch.events[0].nativeSource.entered && reads==3,
        "release carries the retired key's native source after it leaves the held snapshot");
    decision={29,true,false};send(filter,buttons({29}),1,reader);
    check(filter.activeCustomMode(1)==3,"native-suppressed Jog does not clear a custom mode latch");
    send(filter,buttons());decision={29,true,true};batch=send(filter,buttons({31}),1,reader);
    filter.reconcileNativeSources(1,reader);
    check(!batch.nativeModeSelected && !filter.activeCustomMode(1),
        "actual unowned native ownership suspends custom dial without guessing a mode-selection effect");
    send(filter,buttons());
    check(filter.activeCustomMode(1)==3,"native pressed-tree membership alone cannot erase the saved custom mode latch");
    filter.nativeModeSelected(1);
    check(!filter.activeCustomMode(1),"confirmed explicit native mode effect clears the existing custom latch");
    send(filter,buttons());decision={49,true,false};send(filter,buttons({49}),1,reader);
    check(!filter.nativeEscHeld(1),"native-suppressed owned ESC does not invent ordinary wheel inhibition");
    send(filter,buttons());decision={49,true,true};send(filter,buttons({49}),1,reader);filter.invalidateInput();
    check(filter.nativeEscHeld(1),"native source projection remains latched across owned context invalidation");
    send(filter,buttons());decision={0,true,true};send(filter,buttons({31}),1,reader);
    check(filter.nativeHeld(1),"invalid native identity remains unknown rather than asserting suppression");
    send(filter,buttons());
    const Source::Reader failed=[](std::uint16_t,Source::Observation)->Source {throw std::runtime_error("source unavailable");};
    batch=send(filter,buttons({17}),1,failed);
    check(!batch.unchanged && batch.eventCount==1 && !batch.events[0].nativeSource.valid,
        "failed native observation never exposes an owned custom button to native dispatch");
    Filter initialFilter;initialFilter.connect(1);initialFilter.publish({{17,170,Filter::Role::Actions,true}});
    decision={67,true,true};batch=send(initialFilter,buttons({17}),1,reader);
    check(initial && batch.eventCount==0 && initialFilter.waitingForNeutral(1),
        "initial held observation stays distinguishable and quarantined until actual release");
    Filter reconciled;reconciled.connect(1);reconciled.publish({{3,30,Filter::Role::Mode},{17,170,Filter::Role::Actions,true}});
    send(reconciled,buttons());send(reconciled,buttons({3}));send(reconciled,buttons());
    decision={31,true,false};send(reconciled,buttons({31}),1,reader);
    const auto pendingWheel=send(reconciled,wheel()).events[0];
    Source::Observation seen=Source::Observation::Initial;
    const Source::Reader actual=[&](std::uint16_t raw,Source::Observation observation) {
        seen=observation;return Source{raw,true,true};
    };
    reconciled.reconcileNativeSources(1,actual);
    check(seen==Source::Observation::AfterForward && reconciled.nativeHeld(1) && !reconciled.currentWheel(pendingWheel),
        "actual native forwarding ownership retires an earlier custom wheel lease through existing revision");
    const Source::Reader suppressed=[](std::uint16_t raw,Source::Observation){return Source{raw,true,false};};
    reconciled.reconcileNativeSources(1,suppressed);
    check(!reconciled.nativeHeld(1) && reconciled.activeCustomMode(1)==3,
        "actual absence after native callback restores custom wheel ownership without a new press");
    send(reconciled,buttons());decision={67,true,true};send(reconciled,buttons({17}),1,reader);
    int ownedReads=0;
    reconciled.reconcileNativeSources(1,[&](std::uint16_t,Source::Observation){++ownedReads;return Source{};});
    check(!ownedReads && send(reconciled,wheel()).events[0].nativeSource.logicalKey==67,
        "native readback cannot overwrite an owned episode's captured native decision");
    const auto modeLease=send(reconciled,wheel()).events[0];reconciled.nativeModeSelected(1);
    check(!reconciled.currentWheel(modeLease),"explicit native mode choice retires outstanding custom held wheel work");
}
}
