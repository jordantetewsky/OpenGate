// SPDX-License-Identifier: MIT
#include <cstdio>
#include "../../../src/platforms/macos/speededitornativenodeownership.h"
namespace M=Unbound::MacSpeedEditorNativeModeIntent;
namespace L=Unbound::MacSpeedEditorNativeMutexLease;
namespace N=Unbound::MacSpeedEditorNativeNodeOwnership;
int main(){int checks=0,failures=0;auto check=[&](bool ok,const char *name){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    constexpr std::uintptr_t device=0x100000;L::state().slide=0;
    check(M::publish(1,device),"immutable native registration publishes projection");
    check(!M::publish(1,device+8) && !M::publish(0,device),"registration cannot move to another native device");
    check(L::installMode(M::observe),"mode projection subscribes to sole native mutex broker");
    L::Frame frame{};frame.link=0x1009b22d4ULL;frame.preserved[0]=device;frame.preserved[1]=1;
    L::route(frame);auto state=M::capture(device);
    check(state.generation==1 && state.revision==1 && state.requestedMode==1,"notify exit projects Jog without requiring a605 enqueue");
    frame.preserved[1]=3;L::route(frame);state=M::capture(device);
    check(state.revision==2 && state.requestedMode==3,"subsequent native Scroll intent has a distinct revision");
    L::route(frame);check(M::capture(device).revision==3,"same-mode native toggle remains a distinct intent");
    frame.link=0x101486b58ULL;L::route(frame);check(M::capture(device).revision==3,"native queue unlock cannot masquerade as mode selection");
    frame.link=0x1009b22d4ULL;frame.preserved[1]=1;
    {N::SourceScope source(3,device);L::route(frame);check(M::capture(device).revision==3,"managed provisional source mode is not a permanent native intention");}
    L::route(frame);check(M::capture(device).revision==4,"unowned native intent resumes when managed scope ends");
    frame.preserved[0]=device+8;L::route(frame);check(M::capture(device).revision==4,"another physical device cannot alter this registration's intention");
    M::retire(1);check(!M::capture(device).generation,"disconnect retires the projection before pointer reuse");
    check(M::publish(2,device),"new immutable generation may reuse a released native pointer");
    frame.preserved[0]=device;L::route(frame);state=M::capture(device);
    check(state.generation==2 && state.revision==1,"reconnected source never inherits predecessor's native intent");
    alignas(16) std::uintptr_t setterFrame[2]{0,0x1009b3958ULL};
    frame.frame=reinterpret_cast<std::uintptr_t>(setterFrame);frame.preserved[1]=2;L::route(frame);state=M::capture(device);
    check(state.selectionRevision==2 && state.selectedMode==2,"verified native mode branch records an explicit selection receipt");
    setterFrame[1]=0x1009b3b90ULL;frame.preserved[1]=1;L::route(frame);state=M::capture(device);
    check(state.revision==3 && state.selectionRevision==2 && state.selectedMode==2,"later held-function Jog does not erase earlier explicit mode receipt");
    frame.frame=1;L::route(frame);state=M::capture(device);
    check(state.revision==4 && state.selectionRevision==2,"invalid native frame cannot manufacture explicit selection");
    frame.frame=reinterpret_cast<std::uintptr_t>(setterFrame);setterFrame[1]=0x1009b3958ULL;
    {N::SourceScope source(3,device);L::route(frame);}
    check(M::capture(device).selectionRevision==2,"managed source cannot manufacture an explicit native mode choice");
    M::retire(2);std::printf("native mode intent: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
