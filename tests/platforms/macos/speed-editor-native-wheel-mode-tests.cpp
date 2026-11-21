// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/speededitornativewheelmode.h"
#include <cstdio>
#include <cstring>
#include "speed-editor-wheel-mode-fixture.h"
#include <limits>

namespace {
using Access=Unbound::SpeedEditorNativeWheelMode;
using Address=Access::Address;
int checks=0,failures=0;
void check(bool pass,const char *message) {++checks;if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}}
using Fixture=SpeedEditorWheelModeFixtureSupport::Fixture;
}
int main() {
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();const auto before=access.snapshot(f.device,f.hid);
        check(before.ok() && before.mode==2 && before.jogScale==5.0 && !before.pressedCount && !before.heldKind,
            "calibration snapshot copies current native mode and Jog sensitivity");
        auto result=access.requestMode(f.device,f.hid,1);
        check(result.ok && result.changed && result.snapshot.mode==1 && f.setters==1,"relative Jog request verifies native readback");
        result=access.requestMode(f.device,f.hid,1);
        check(result.ok && !result.changed && f.setters==1,"same mode skips native setter");
        f.put(f.device+0x90,3);result=access.requestMode(f.device,f.hid,3);
        check(result.ok && !result.changed && f.setters==1,"same Scroll mode never triggers native alternate-scroll toggle");
        check(f.locks==f.unlocks && !f.locked,"success paths balance native lock");
    }
    for(int bad=0;bad<8;++bad) {
        Fixture f(0x10000,0x20000,check);auto access=f.access();
        if(bad==0)f.verified=false;
        if(bad==1)f.actualLoop=7;
        if(bad==2)f.put(f.device,Address(7));
        if(bad==3)f.put(f.device+0x318,Address(7));
        if(bad==4)f.put(f.device+0x288,(unsigned char)1);
        if(bad==5)f.put(f.device+0x30,Address(7));
        if(bad==6)f.put(0x11d2b9b58ULL,Address(7));
        if(bad==7)f.put(Fixture::holder,(unsigned char)0);
        const auto result=access.requestMode(f.device,f.hid,1);
        check(!result.ok && *result.reason && !f.locks && !f.setters,"identity/thread/code failures never enter native lock or setter");
    }
    for(int bad=0;bad<7;++bad) {
        Fixture f(0x10000,0x20000,check);auto access=f.access();
        if(bad==0)f.put(f.device+0x88,std::uint64_t(1));
        if(bad==1)f.put(f.device+0xa0,13);
        if(bad==2)f.put(0x11df74450ULL,(unsigned char)1);
        if(bad==3)f.put(f.device+0xa8,std::numeric_limits<double>::quiet_NaN());
        if(bad==4)f.closeDuringLock=true;
        if(bad==5)f.put(f.device+0x90,99);
        if(bad==6)f.memory.erase(0x11df74450ULL);
        const auto result=access.requestMode(f.device,f.hid,1);
        check(!result.ok && *result.reason && !f.setters && f.locks==1 && f.unlocks==1,
            "native held operation, slow delay, invalid state or lifetime change prevents mutation and releases lock");
    }
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();f.lockSucceeds=false;
        check(!access.snapshot(f.device,f.hid).ok() && !f.unlocks && !f.setters,"failed lock acquisition never unlocks unowned lock");
    }
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();f.writeSucceeds=false;
        const auto result=access.requestMode(f.device,f.hid,1);
        check(!result.ok && !result.changed && f.setters==1 && f.unlocks==1,"failed hardware mode write is reported from unchanged native readback");
        check(!access.requestMode(f.device,f.hid,0).ok && f.setters==1,"unknown initial mode cannot be invented as restoration target");
    }
    std::printf("native wheel mode access: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
