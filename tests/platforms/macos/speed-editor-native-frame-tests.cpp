// SPDX-License-Identifier: MIT
#include <cstdio>
#include "../../../src/platforms/macos/speededitornativeframe.h"
using Frame=Unbound::MacSpeedEditorNativeFrame::Frame;
extern "C" {__attribute__((used)) inline Unbound::MacSpeedEditorNativeFrame::FastPass FixtureNativeFastPass;}
static int routed=0,forwarded=0;static Frame observed{};
extern "C" __attribute__((noinline)) std::uintptr_t FixtureNativeTarget(std::uintptr_t a,std::uintptr_t b,std::uintptr_t c,std::uintptr_t d){++forwarded;return a+2*b+3*c+4*d;}
extern "C" __attribute__((used,noinline)) std::uintptr_t FixtureNativeRoute(const Frame *frame) noexcept {++routed;observed=*frame;return reinterpret_cast<std::uintptr_t>(&FixtureNativeTarget);}
#if defined(__aarch64__)
extern "C" void FixtureNativeObservedReturn();
extern "C" __attribute__((naked,noinline)) std::uintptr_t FixtureNativeEntry(std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t){
    OPENGATE_SPEED_EDITOR_NATIVE_FAST_FRAME(FixtureNativeFastPass,FixtureNativeRoute)
}
extern "C" __attribute__((naked,noinline)) std::uintptr_t FixtureNativeObserved(std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t){
    __asm__ volatile("stp x19, x30, [sp, #-16]!\nmov x19, #0x1234\nbl _FixtureNativeEntry\n"
        ".globl _FixtureNativeObservedReturn\n_FixtureNativeObservedReturn:\n"
        "mov x8, #0x1234\ncmp x19, x8\ncsel x0, x0, xzr, eq\nldp x19, x30, [sp], #16\nret\n");
}
extern "C" __attribute__((naked,noinline)) std::uintptr_t FixtureNativeUnobserved(std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t){
    __asm__ volatile("stp x19, x30, [sp, #-16]!\nmov x19, #0x4321\nbl _FixtureNativeEntry\n"
        "mov x8, #0x4321\ncmp x19, x8\ncsel x0, x0, xzr, eq\nldp x19, x30, [sp], #16\nret\n");
}
#endif
int main(){int checks=0,failures=0;auto check=[&](bool ok,const char *message){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
#if defined(__aarch64__)
    const auto original=reinterpret_cast<std::uintptr_t>(&FixtureNativeTarget),caller=reinterpret_cast<std::uintptr_t>(&FixtureNativeObservedReturn);
    check(FixtureNativeFastPass.initialize(original,{caller}),"guarded table publishes before entry use");
    check(FixtureNativeFastPass.initialize(original,{caller}),"same immutable table can be leased again");
    check(!FixtureNativeFastPass.initialize(original,{caller+4}),"another caller table cannot overwrite in-flight forwarding");
    check(!FixtureNativeFastPass.initialize(original+4,{caller}),"another original cannot overwrite in-flight forwarding");
    check(FixtureNativeUnobserved(1,2,3,4)==30 && routed==0 && forwarded==1,"unrelated caller tail-forwards once with arguments and callee register intact");
    check(FixtureNativeObserved(5,6,7,8)==70 && routed==1 && forwarded==2,"guarded caller routes once then tail-forwards unchanged arguments");
    check(observed.arguments[0]==5 && observed.arguments[3]==8 && observed.preserved[0]==0x1234 && observed.link==caller,"frame preserves native arguments, callee register and original LR");
    check(FixtureNativeUnobserved(9,10,11,12)==110 && routed==1 && forwarded==3,"unrelated calls still bypass observer after guarded call");
#else
    check(sizeof(Frame)==128,"shared frame declaration compiles on unsupported architecture");
#endif
    std::printf("native frame fast pass: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
