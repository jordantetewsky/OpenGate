// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/speededitornativewheelmode.h"
#include "../../../src/platforms/macos/speededitorwheeloverride.h"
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
    for(int bad=0;bad<9;++bad) {
        Fixture f(0x10000,0x20000,check);auto access=f.access();
        if(bad==0)f.verified=false;
        if(bad==1)f.actualLoop=7;
        if(bad==2)f.put(f.device,Address(7));
        if(bad==3)f.put(f.device+0x318,Address(7));
        if(bad==4)f.put(f.device+0x288,(unsigned char)1);
        if(bad==5)f.put(f.device+0x30,Address(7));
        if(bad==6)f.put(0x11d2b9b58ULL,Address(7));
        if(bad==7)f.put(Fixture::holder,(unsigned char)0);
        if(bad==8)f.put(0x11d2b9b60ULL,Address(7));
        const auto result=access.requestMode(f.device,f.hid,1);
        check(!result.ok && *result.reason && !f.locks && !f.setters,"identity/thread/code failures never enter native lock or setter");
    }
#if defined(__aarch64__)
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();
        auto &node=Unbound::MacSpeedEditorNativeMutexLease::state();
        const auto oldSlide=node.slide.load();const auto oldClients=node.clients.load();
        node.slide=0;node.clients=1;
        f.put(0x11d2b9b60ULL,reinterpret_cast<Address>(&OpenGateSpeedEditorQueueUnlock));
        check(access.snapshot(f.device,f.hid).ok(),"wheel guard accepts exact currently owned shared queue unlock");
        node.clients=0;
        check(!access.snapshot(f.device,f.hid).ok(),"same wrapper address is rejected after its shared lease retires");
        node.slide=oldSlide;node.clients=oldClients;
    }
#endif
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
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();
        check(access.requestNativeJog(f.device,f.hid).ok && f.notifications==1 && f.setters==0,
            "resolved Native Jog uses notification path independently of temporary setter");
        const auto repeated=access.requestNativeJog(f.device,f.hid);
        check(repeated.ok && !repeated.changed && f.notifications==2,"already Jog still delivers native notification exactly once");
        f.put(f.device+0x88,std::uint64_t(1));
        check(!access.requestNativeJog(f.device,f.hid).ok && f.notifications==2,"Native source notification rejects another native held operation");
    }
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();Unbound::SpeedEditorWheelOverride lease(&access);
        check(lease.provisionNativeJog(1,17,f.device,f.hid).ok,"provisional Native source acquires existing relative-mode lease");
        const auto eligible=lease.nativeJogEligibility(1,17);
        check(eligible && eligible->load() && !lease.provisionNativeJog(1,18,f.device,f.hid).ok,
            "one exact Native source token owns each registration's provisional mode");
        lease.reconcile(1,f.device,f.hid,false,false);
        check(access.snapshot(f.device,f.hid).mode==1,"raw release cannot restore mode before native605 outcome completes");
        check(!lease.completeNativeJog(1,18,true) && eligible->load(),"foreign successor token cannot commit another source");
        check(lease.completeNativeJog(1,17,false) && !eligible->load(),"cancel retires queue-visible source eligibility atomically");
        lease.reconcile(1,f.device,f.hid,false,false);
        check(access.snapshot(f.device,f.hid).mode==2 && !lease.active(1),"canceled Native preparation restores original Shuttle through existing lease");
        lease.provisionNativeJog(1,19,f.device,f.hid);const auto committed=lease.nativeJogEligibility(1,19);
        check(lease.completeNativeJog(1,19,true) && committed->load(),"successful source completion commits without appearing canceled");
        lease.reconcile(1,f.device,f.hid,false,false);
        check(access.snapshot(f.device,f.hid).mode==1 && !lease.active(1),"committed Native outcome leaves Jog selected after custom lease drains");
        lease.provisionNativeJog(1,20,f.device,f.hid);const auto nativeChoice=lease.nativeJogEligibility(1,20);
        f.put(f.device+0x90,3);lease.reconcile(1,f.device,f.hid,false,true);
        check(!nativeChoice->load() && !lease.completeNativeJog(1,20,true) && access.snapshot(f.device,f.hid).mode==3,
            "physical native mode selection retires provisional source before its queued effects");
    }
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();Unbound::SpeedEditorWheelOverride lease(&access);
        f.nativeMode(3);f.nativeMode(3);
        check(access.snapshot(f.device,f.hid).scrollAlternate,"native repeated Scroll selects alternate mode");
        lease.reconcile(7,f.device,f.hid,true,false);
        check(access.snapshot(f.device,f.hid).mode==1 && !access.snapshot(f.device,f.hid).scrollAlternate,
            "custom temporary mode uses ordinary Jog");
        lease.reconcile(7,f.device,f.hid,false,false);
        const auto restored=access.snapshot(f.device,f.hid);
        check(restored.mode==3 && restored.scrollAlternate && restored.jogScale==5.0,
            "release or profile clear restores exact native Scroll alternate and sensitivity");
        check(f.setters==3,"alternate restoration uses verified mode selection then native Scroll toggle");
    }
    {
        namespace Intent=Unbound::MacSpeedEditorNativeModeIntent;
        Fixture f(0x10000,0x20000,check);auto access=f.access();Unbound::SpeedEditorWheelOverride lease(&access);
        check(Intent::publish(8,f.device),"publish immutable source for native mode intent");
        lease.provisionNativeJog(8,91,f.device,f.hid);
        const auto bound=lease.nativeJogIntent(8,91);
        check(bound.generation==8 && Intent::matches(8,f.device,bound.revision),"source binds current native intent revision");
        Unbound::MacSpeedEditorNativeFrame::Frame frame{};
        frame.link=Unbound::MacSpeedEditorNativeMutexLease::state().slide.load()+0x1009b22d4ULL;
        frame.preserved[0]=f.device;frame.preserved[1]=3;
        Intent::observe(frame);f.nativeMode(3);
        check(!Intent::matches(8,f.device,bound.revision) && !lease.completeNativeJog(8,91,true),
            "native selection immediately prevents stale source commit before routing reconciliation");
        lease.reconcile(8,f.device,f.hid,false,false);
        check(!lease.active(8) && access.snapshot(f.device,f.hid).mode==3,
            "cleanup consumes native intent and preserves latest native selection without another raw report");
        lease.reconcile(8,f.device,f.hid,true,false);
        Intent::observe(frame);f.nativeMode(3);f.nativeMode(3);
        lease.reconcile(8,f.device,f.hid,true,false);
        lease.reconcile(8,f.device,f.hid,false,false);
        check(access.snapshot(f.device,f.hid).mode==3 && access.snapshot(f.device,f.hid).scrollAlternate,
            "active custom owner adopts native alternate baseline and restores it on profile clear");
        f.nativeMode(2);lease.reconcile(8,f.device,f.hid,true,false);
        Intent::observe(frame); // Simulate failed native hardware write: actual mode remains Jog.
        lease.reconcile(8,f.device,f.hid,false,false);
        check(access.snapshot(f.device,f.hid).mode==2,"failed native requested mode never replaces prior restoration baseline");
        lease.reconcile(8,f.device,f.hid,true,false);
        alignas(16) std::uintptr_t caller[2]{0,Unbound::MacSpeedEditorNativeMutexLease::state().slide.load()+0x1009b3958ULL};
        frame.frame=reinterpret_cast<std::uintptr_t>(caller);frame.preserved[1]=2;
        Intent::observe(frame);f.nativeMode(2);
        frame.frame=0;frame.preserved[1]=1;Intent::observe(frame);f.nativeMode(1);
        const auto selected=lease.reconcile(8,f.device,f.hid,true,false);
        check(selected.nativeModeSelected && !lease.active(8) && access.snapshot(f.device,f.hid).mode==1,
            "explicit native selection exits custom mode even when later native held operation chooses Jog");
        check(!lease.reconcile(8,f.device,f.hid,false,false).nativeModeSelected,
            "each explicit native selection receipt is consumed once");
        lease.reconcile(8,f.device,f.hid,true,false);lease.reconcile(8,f.device,f.hid,false,false);
        frame.frame=reinterpret_cast<std::uintptr_t>(caller);frame.preserved[1]=3;Intent::observe(frame);
        check(lease.reconcile(8,f.device,f.hid,false,false).nativeModeSelected,
            "inactive override still consumes physical selection call without claiming hardware success");
        Intent::retire(8);
    }
    {
        Fixture f(0x10000,0x20000,check);auto access=f.access();Unbound::SpeedEditorWheelOverride lease(&access);
        f.failNextWriteReadback=true;
        check(!lease.reconcile(9,f.device,f.hid,true,false).ok && lease.active(9) && f.get<int>(f.device+0x90)==1,
            "uncertain readback after actual hardware mutation retains original restoration owner");
        check(lease.reconcile(9,f.device,f.hid,false,false).ok && !lease.active(9) && access.snapshot(f.device,f.hid).mode==2,
            "profile cleanup restores original mode after a successful write with failed readback");
    }
    std::printf("native wheel mode access: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
