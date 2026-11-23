// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"

namespace ReportFilterTests {
inline void wheelLifetimeChecks() {
    Filter f;f.connect(1);f.connect(2);
    f.publish({{3,30,Filter::Role::Mode},{15,150,Filter::Role::Modifier},{16,160,Filter::Role::Modifier}});
    send(f,buttons());send(f,buttons(),2);
    send(f,buttons({3}));send(f,buttons({3}),2);
    const auto first=send(f,wheel()).events[0];
    const auto other=send(f,wheel(),2).events[0];
    send(f,buttons());
    check(f.current(first),"mode-button release does not retire latched wheel events");
    send(f,buttons({15,16}));
    check(!f.current(first) && f.current(other),"modifier transition retires only its device's previous wheel events");
    const auto modified=send(f,wheel()).events[0];
    send(f,buttons({16,15}));
    check(f.current(modified),"HID slot reorder is not a modifier transition");
    send(f,buttons());send(f,buttons({15,16}));
    check(!f.current(modified),"same modifier set after a release cannot revive old wheel input");
    const auto resumed=send(f,wheel()).events[0];
    check(f.current(resumed),"new wheel event uses current ownership revision");
    send(f,buttons({29}));send(f,buttons());
    check(!f.current(resumed),"native mode selection retires custom wheel input");
}
}
