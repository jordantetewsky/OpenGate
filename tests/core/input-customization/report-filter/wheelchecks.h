// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"

namespace ReportFilterTests {
inline void wheelChecks() {
    Filter filter;filter.connect(1);
    filter.publish({{3,30,Filter::Role::Mode},{4,40,Filter::Role::Actions,true},
        {5,50,Filter::Role::Actions,true},{15,150,Filter::Role::Modifier},{28,280}});
    send(filter,buttons());
    auto batch=send(filter,join(buttons({3}),wheel(-9123)));
    check(batch.eventCount==2 && batch.events[1].kind==Filter::Kind::Wheel &&
        batch.events[1].token==30 && batch.events[1].wheelUnits==-9123 && batch.length==13,
        "mode press affects later wheel record in same callback; raw signed magnitude preserved");
    send(filter,buttons());
    check(send(filter,wheel()).events[0].token==30,"custom wheel mode persists after mode key release");
    check(filter.activeCustomMode(1)==3,"mode projection persists after physical mode-key release");
    send(filter,buttons({4}));
    check(send(filter,wheel()).events[0].token==40,"held wheel temporarily overrides persistent mode");
    check(filter.activeCustomMode(1)==0,"held wheel projection does not falsely light the retained mode latch");
    send(filter,buttons({4,5,15}));batch=send(filter,wheel(78));
    check(batch.eventCount==1 && batch.events[0].token==50 && batch.events[0].heldModifiers[0]==15,
        "most recent held wheel wins and sees active modifier snapshot");
    send(filter,buttons({4}));check(send(filter,wheel()).events[0].token==40,"release restores previous held-wheel owner");
    send(filter,buttons());check(send(filter,wheel()).events[0].token==30,"last hold release restores persistent mode");
    send(filter,buttons({15}));check(filter.activeCustomMode(1)==3,"modifier preserves active mode identity while changing its assignments");
    send(filter,buttons());
    send(filter,buttons({28}));check(send(filter,wheel()).events[0].token==30,"custom action on native mode key does not exit custom mode");
    batch=send(filter,join(buttons({29}),wheel()));
    check(batch.eventCount==1 && !batch.events[0].pressed && same(batch,join(buttons({29}),wheel())),
        "unowned native JOG selection exits custom mode before following wheel record");
    check(batch.nativeModeSelected==29,"native mode selection is explicit callback metadata");
    check(filter.wheelOwnership(1).token==0,"native mode selection clears custom wheel ownership query");
    check(filter.activeCustomMode(1)==0,"native mode selection clears custom mode projection");
    send(filter,buttons());
    filter.publish({},999);batch=send(filter,wheel(0x12345678,3));
    check(batch.eventCount==1 && batch.length==0 && batch.events[0].rawKey==0 && batch.events[0].token==999 &&
        batch.events[0].wheelUnits==0x12345678 && batch.events[0].wheelFlags==3,"explicit ordinary dial mapping uses separate token and retains raw units/flags");
    const Bytes auxiliary{10,1,2,3,4};
    batch=send(filter,join(join(auxiliary,wheel()),auxiliary));
    check(batch.eventCount==1 && same(batch,join(auxiliary,auxiliary)),"owned wheel removal preserves preceding/following auxiliary records exactly");
    filter.publish({});check(send(filter,wheel()).unchanged,"Native profile restores ordinary dial bytes immediately");
    filter.publish({{4,40,Filter::Role::Actions,true}});send(filter,buttons({4}));
    filter.publish({});batch=send(filter,wheel());
    check(batch.length==0 && batch.eventCount==0,"publication retains hidden old held-wheel ownership without stale commands");
    send(filter,buttons());check(send(filter,wheel()).unchanged,"old held-wheel ownership drains at release");
    Filter priority;priority.connect(1);
    priority.publish({{3,30,Filter::Role::Mode},{4,40,Filter::Role::Actions,true}});
    send(priority,buttons());send(priority,buttons({3}));send(priority,buttons());
    send(priority,buttons({44}));batch=send(priority,wheel());
    check(priority.wheelOwnership(1).token==0,"native held priority also governs hardware ownership query");
    check(priority.activeCustomMode(1)==0,"native held operation dims retained custom mode");
    check(priority.nativeHeld(1) && batch.unchanged && batch.eventCount==0,
        "native AUDIO LEVEL hold takes priority over custom latched wheel mode");
    send(priority,buttons());batch=send(priority,wheel());
    check(priority.activeCustomMode(1)==3,"native release restores custom mode projection");
    check(!priority.nativeHeld(1) && batch.eventCount==1 && batch.events[0].token==30,
        "custom latched mode resumes after native hold release");
    send(priority,buttons({4,14}));batch=send(priority,wheel());
    check(batch.unchanged && batch.eventCount==0,
        "same-report native TRANS DUR and custom held wheel yield to native");
    send(priority,buttons({4}));batch=send(priority,wheel());
    check(batch.eventCount==1 && batch.events[0].token==40,
        "custom held wheel resumes only after native key releases");
    priority.publish({});send(priority,buttons({4,11}));batch=send(priority,wheel());
    check(priority.wheelOwnership(1).token==40 && !priority.wheelOwnership(1).dispatchable,
        "stale owned hold remains queryable but cannot dispatch");
    check(batch.length==0 && batch.eventCount==0,
        "old custom held-wheel ownership remains hidden despite newly held native ROLL");
    send(priority,buttons({11}));batch=send(priority,wheel());
    check(batch.unchanged && batch.eventCount==0,"stale custom hold release restores native ROLL wheel");
    send(priority,buttons());priority.publish({},999);send(priority,buttons({44}));
    batch=send(priority,wheel());check(batch.unchanged && batch.eventCount==0,
        "ordinary custom dial mapping also yields to native held operations");
    Filter initial;initial.connect(1);initial.publish({{4,40,Filter::Role::Actions,true}});
    batch=send(initial,join(buttons({4}),wheel()));
    check(batch.length==13 && batch.eventCount==0,"first-report quarantined held-wheel key hides wheel until neutral");
    Filter observedMode;observedMode.connect(1);observedMode.publish({{3,30,Filter::Role::Mode}});
    send(observedMode,buttons());send(observedMode,buttons({3}));send(observedMode,buttons());
    observedMode.pause("fixture failure");check(observedMode.activeCustomMode(1)==0,"input failure clears projected active mode");
    observedMode.publish({{3,31,Filter::Role::Mode}});check(observedMode.activeCustomMode(1)==0,"profile publication does not carry an old active mode");
    send(observedMode,buttons({3}));send(observedMode,buttons());observedMode.retire(1);
    check(observedMode.activeCustomMode(1)==0,"disconnect retires active mode projection");
}
}
