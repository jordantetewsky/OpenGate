// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"
namespace ReportFilterTests {
inline void boundaryChecks() {
    Filter filter;filter.connect(1);
    filter.publish({{3,30,Filter::Role::Mode},{4,40,Filter::Role::Actions,true},
        {15,150,Filter::Role::Modifier},{49,490,Filter::Role::Actions,false,true}},999);
    send(filter,buttons());send(filter,buttons({3}));send(filter,buttons());
    const auto oldModeWheel=send(filter,wheel()).events[0];
    send(filter,buttons({15}));const auto oldPress=send(filter,buttons({15,4})).events[0];
    const auto oldHeldWheel=send(filter,wheel()).events[0];
    filter.invalidateInput();
    check(!filter.current(oldPress) && !filter.current(oldModeWheel) && !filter.currentWheel(oldHeldWheel),
        "context boundary retires queued buttons, mode motion and native continuous wheel lease");
    auto batch=send(filter,join(buttons({15,4}),wheel()));
    check(batch.eventCount==0 && same(batch,buttons()),
        "held action and modifier stay hidden across context boundary without stale gesture or wheel delivery");
    batch=send(filter,buttons({15}));
    check(batch.eventCount==0,"old action release cannot finish a gesture in the new context");
    batch=send(filter,wheel());
    check(batch.eventCount==1 && batch.events[0].token==30 && !batch.events[0].modifierCount &&
        filter.currentWheel(batch.events[0]) && filter.activeCustomMode(1)==3,
        "persistent mode resumes in new epoch without carrying held modifier into new context");
    send(filter,buttons());batch=send(filter,buttons({4,15}));
    check(batch.eventCount==2 && batch.events[0].modifierCount==1 && filter.current(batch.events[0]),
        "fresh physical press reuses unchanged mappings and reactivates modifier");
    send(filter,buttons());send(filter,buttons({49}));filter.invalidateInput();
    check(filter.nativeEscHeld(1) && send(filter,wheel()).unchanged,
        "context cancellation preserves physical native ESC wheel inhibition through release");
    send(filter,buttons());check(!filter.nativeEscHeld(1),"real ESC release ends inhibition after context cancellation");
    send(filter,buttons({29}));filter.invalidateInput();
    check(send(filter,wheel()).unchanged && !filter.activeCustomMode(1),
        "native Jog selection remains effective through context cancellation");
    send(filter,buttons());batch=send(filter,wheel());
    check(batch.eventCount==1 && batch.events[0].token==999,"ordinary dial mapping survives input invalidation");
    filter.pause("delivery-failed");filter.invalidateInput();
    check(!filter.current(batch.events[0]) && std::string(filter.failure())=="delivery-failed",
        "focus transition cannot silently recover a paused delivery failure");
}
}
