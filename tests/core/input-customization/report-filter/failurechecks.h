// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"

namespace ReportFilterTests {
inline void failureChecks() {
    Filter native;native.connect(1);native.publish({});
    const Bytes malformed{4,1};
    check(send(native,malformed).unchanged && !*native.failure(),"Native mode preserves malformed bytes unchanged");
    Bytes oversized(129,7);
    const auto big=send(native,oversized);
    check(big.unchanged && big.length==129,"Native mode preserves original pointer/length for oversized report");
    const Bytes unknown{7,1,99};
    check(send(native,unknown).unchanged,"native unknown bytes remain unchanged");
    Filter missing;missing.publish({{4,40}});
    const auto unregistered=send(missing,buttons({4}));
    check(!unregistered.unchanged && unregistered.length==0 && *missing.failure(),
        "unknown registration cannot leak configured custom buttons into native processing");
    Filter filter;filter.connect(1);filter.publish({{4,40},{5,50}});send(filter,buttons());
    const auto down=send(filter,buttons({4}));
    auto broken=join(buttons({5}),malformed);
    const auto rejected=send(filter,broken);
    check(!rejected.accepted && !rejected.unchanged && rejected.length==0 && rejected.eventCount==0 &&
        *filter.failure() && !filter.current(down.events[0]),"malformed trailing record rejects whole frame before any state change");
    const auto stillHeld=send(filter,buttons({4,5}));
    check(stillHeld.eventCount==0 && same(stillHeld,buttons({0,5})) && filter.pending(),
        "failure retains prior owned press hiding while pausing new ownership");
    check(send(filter,buttons({5})).eventCount==0 && !filter.pending(),"valid later snapshot drains hidden key after failure");
    filter.publish({{4,60}});send(filter,buttons());
    const auto unknownMixed=send(filter,join(unknown,buttons({4})));
    check(unknownMixed.accepted && same(unknownMixed,join(unknown,buttons())) && unknownMixed.eventCount==1,
        "unknown one-byte tags keep native framing and do not hide following recognized button record");
    filter.pause("fixture-delivery-overflow");
    check(!filter.current(unknownMixed.events[0]) && same(send(filter,buttons({4})),buttons()),
        "delivery overflow cancels queued commands while retaining held-key suppression");
    filter.publish({});send(filter,buttons());
    check(!filter.pending(),"stopped runtime can finish draining hidden ownership");
    Filter devices;devices.publish({{4,1}});
    for(std::uint64_t id=1;id<=8;++id)check(devices.connect(id),"bounded device slot available");
    check(!devices.connect(9) && *devices.failure(),"ninth registration fails explicitly without unbounded state");
    devices.retire(4);check(devices.connect(9),"retired registration slot is reusable with fresh generation");
    check(!devices.publish({{4,1},{4,2}}),"duplicate mapping rejected as complete configuration");
    check(!devices.publish({{500,1}}),"unproven physical ID cannot be admitted");
    Filter burst;burst.connect(1);burst.publish(allKeys());send(burst,buttons());
    Bytes reports;
    for(int i=0;i<9;++i)reports=join(reports,i%2?buttons():buttons({1,2,3,4,5,6}));
    const auto batch=send(burst,reports);
    check(batch.accepted && batch.eventCount==54 && batch.length==117 && !*burst.failure(),
        "maximum-size repeated multi-key snapshots retain ordered bounded edges");
}
}
