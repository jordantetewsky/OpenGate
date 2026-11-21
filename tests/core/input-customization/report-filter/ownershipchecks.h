// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"

namespace ReportFilterTests {
inline void ownershipChecks() {
    Filter filter;check(filter.connect(1) && filter.publish(allKeys()),"all43 physical mappings accepted");
    send(filter,buttons());
    for(const auto &entry:Unbound::SpeedEditorPhysicalKeys::inventory) {
        const auto source=buttons({entry.rawKey});const auto copy=source;
        const auto down=send(filter,source);
        check(source==copy,"source input buffer is immutable");
        check(down.accepted && !down.unchanged && down.eventCount==1 && down.events[0].pressed &&
            down.events[0].rawKey==entry.rawKey && down.events[0].token==100+entry.rawKey &&
            same(down,buttons()),"every physical button owns one press and is absent from native held set");
        const auto up=send(filter,buttons());
        check(up.eventCount==1 && !up.events[0].pressed && up.events[0].pressSequence==down.events[0].pressSequence,
            "every physical release retains immutable press identity");
    }
    check(!filter.pending(),"all43 ownership drains after release");
    filter.publish({{4,10},{15,11,Filter::Role::Modifier}});
    const auto combined=send(filter,buttons({4,15,51}));
    check(combined.eventCount==2 && combined.events[0].rawKey==4 && combined.events[0].modifierCount==1 &&
        combined.events[0].heldModifiers[0]==15 && combined.events[0].heldCount==3,
        "action sees same-report modifier even when action is earlier slot; native held key remains visible");
    check(same(combined,buttons({0,0,51})),"mixed native/custom report only clears owned slots");
    check(send(filter,buttons({4,15,51})).eventCount==0,"unchanged held snapshot emits no repeated presses");
    send(filter,buttons());
    const auto duplicated=send(filter,buttons({4,4,4}));
    check(duplicated.eventCount==1 && same(duplicated,buttons()),"duplicate physical IDs are one press but all duplicate slots hidden");
    const auto old=duplicated.events[0];
    filter.publish({{4,20}});
    check(!filter.current(old) && filter.pending(),"profile publication invalidates queued commands while retaining hidden held key");
    check(send(filter,buttons({4})).eventCount==0 && same(send(filter,buttons({4})),buttons()),
        "old held key cannot become a new mapping without release");
    check(send(filter,buttons()).eventCount==0 && !filter.pending(),"old-profile release only drains ownership");
    const auto replaced=send(filter,buttons({4}));
    check(replaced.eventCount==1 && replaced.events[0].token==20,"fresh press uses replacement mapping without reconnect");
    filter.publish({});
    check(filter.pending() && same(send(filter,buttons({4})),buttons()),"Native switch keeps old owned press hidden until release");
    send(filter,buttons());
    check(!filter.pending() && send(filter,buttons({4})).unchanged,"Native switch returns fresh presses to native");
    filter.publish({{4,30,Filter::Role::Modifier}});
    const auto nativeHeld=send(filter,buttons({4}));
    check(nativeHeld.unchanged && nativeHeld.eventCount==0,"already-native held key stays native across mapping publication");
    filter.publish({{4,30,Filter::Role::Modifier},{5,40}});
    const auto action=send(filter,buttons({4,5}));
    check(action.eventCount==1 && action.events[0].modifierCount==0,
        "already-native held key does not become a custom modifier halfway through press");
    send(filter,buttons());
    filter.retire(1);filter.connect(2);filter.publish({{4,50}});
    const auto baseline=send(filter,buttons({4}),2);
    check(baseline.eventCount==0 && same(baseline,buttons()) && filter.waitingForNeutral(2),
        "unknown first-report custom hold is quarantined without native action or synthetic press");
    check(filter.connect(2) && filter.waitingForNeutral(2),"idempotent registration cannot reset ownership");
    send(filter,buttons(),2);
    check(!filter.waitingForNeutral(2) && send(filter,buttons({4}),2).eventCount==1,"quarantined registration activates after release and fresh press");
    check(!filter.current(replaced.events[0]),"retired registration cancels its queued events");
}
}
