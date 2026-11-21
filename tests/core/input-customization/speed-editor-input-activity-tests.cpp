// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorinputactivity.h"
#include <cstdio>
using Unbound::SpeedEditorInputActivity;
int main() {
    int failures=0,checks=0;
    const auto check=[&](bool pass,const char *name){++checks;if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    SpeedEditorInputActivity activity;activity.connect(1);
    auto state=activity.snapshot();check(state.deviceCount==1 && state.devices[0].connected && !state.devices[0].knownInput,"connected device remains unknown until a physical report");
    const auto buttons=[&](unsigned key){unsigned char bytes[13]{4};bytes[1]=key&255;bytes[2]=key>>8;activity.observe(1,bytes,sizeof(bytes));};
    buttons(4);state=activity.snapshot();check(state.devices[0].pressedCount==1 && !state.devices[0].pulseCount,"first observed held key is a baseline without invented pulse");
    buttons(0);buttons(4);buttons(0);state=activity.snapshot();
    check(!state.devices[0].pressedCount && state.devices[0].pulseCount==1 && state.devices[0].pulses[0].rawKey==4,"quick press and release retains a pulse after release");
    const auto copy=activity.snapshot();check(copy.devices[0].pulses[0].sequence==state.devices[0].pulses[0].sequence,"snapshots do not consume another monitor's pulses");
    for(unsigned i=0;i<100;++i){buttons(4);buttons(4);buttons(0);}
    state=activity.snapshot();const auto &pulses=state.devices[0];
    check(pulses.pulseCount==64 && pulses.pulses[63].sequence-pulses.pulses[0].sequence==63,"pulse history is bounded and held reports do not duplicate edges");
    const auto wheel=[&](int value,unsigned char flags=0) {
        const auto raw=std::uint32_t(value);unsigned char bytes[]{3,flags,(unsigned char)raw,(unsigned char)(raw>>8),(unsigned char)(raw>>16),(unsigned char)(raw>>24),0};
        activity.observe(1,bytes,sizeof(bytes));
    };
    wheel(-4096);state=activity.snapshot();check(state.devices[0].wheelDirection==-1 && state.devices[0].wheelSequence,"relative wheel direction is signed and sequenced");
    wheel(9000,1);check(activity.snapshot().devices[0].wheelDirection==0,"first absolute position does not invent motion");
    wheel(10000,1);check(activity.snapshot().devices[0].wheelDirection==1,"absolute movement compares successive positions");
    wheel(1000,1);check(activity.snapshot().devices[0].wheelDirection==-1,"absolute movement can reverse");
    buttons(4);unsigned char invalid[]{4,0};activity.observe(1,invalid,sizeof(invalid));
    check(activity.snapshot().devices[0].pressedCount==1 && activity.snapshot().invalidReports==1,"truncated report preserves last known held state");
    unsigned char compound[14]{4};compound[13]=99;activity.observe(1,compound,sizeof(compound));
    check(activity.snapshot().devices[0].pressedCount==1 && activity.snapshot().invalidReports==2,"malformed compound report updates no partial state");
    activity.retire(1);buttons(0);state=activity.snapshot();
    check(!state.devices[0].connected && !state.devices[0].pressedCount && !state.devices[0].pulseCount,"retirement clears held animation and ignores late reports");
    activity.connect(2);unsigned char other[13]{4,44};activity.observe(2,other,sizeof(other));state=activity.snapshot();
    check(state.deviceCount==2 && state.devices[1].generation==2 && state.devices[1].pressed[0]==44,"new registration has independent physical state");
    for(std::uint64_t generation=3;generation<=17;++generation)activity.connect(generation);
    state=activity.snapshot();check(state.deviceCount==16 && !state.capacityExceeded,"retired slot is safely reused at capacity");
    activity.connect(18);check(activity.snapshot().capacityExceeded && activity.snapshot().deviceCount==16,"active device capacity is bounded and explicit");
    std::printf("speed editor input activity: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
