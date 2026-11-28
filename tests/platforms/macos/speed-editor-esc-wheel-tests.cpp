// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <thread>
#include "../../../src/platforms/macos/speededitorenqueuelease.h"
#include "../../../src/platforms/macos/speededitorruntime.h"
#include "../../../src/platforms/macos/speededitornativewheelinhibition.h"
#include "../../core/input-customization/runtimeadmissionfixture.h"
#include "../../../src/core/speededitorreportfilter.h"
namespace {
Unbound::SpeedEditorNativeWheelInhibition projection;
bool gate(std::uintptr_t device){return projection.inhibits(device);}
int nativeCalls=0;
void nativeTarget(void *,int,int,int){++nativeCalls;}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);int checks=0,failures=0;
    const auto check=[&](bool ok,const char *what){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",what);}};
    using namespace Unbound;
    using F=OpenGateTest::RuntimeAdmissionFixture;
    auto controls=SpeedEditorProfileEdits::assign({},"esc","press",{{"command","someVerifiedCommand"}},{});
    controls=SpeedEditorProfileEdits::assign(controls,"esc","double_press",{{"unassigned",true}},{});
    controls=SpeedEditorProfileEdits::assign(controls,"esc","hold",{{"unassigned",true}},{});
    auto profile=F::profile(controls);
    const auto eligibility=F::capability;
    auto plan=SpeedEditorRuntimeAdmission::prepare(profile,eligibility,{"esc"},true,true,true,true);
    check(plan.valid(),"profile accepted by binding parser");
    const auto *esc=plan.control("esc");
    check(esc && esc->status==SpeedEditorRuntimeAdmission::Status::Eligible && esc->nativeEscWheel,"both inherited Native directions admit scoped capability");
    auto without=SpeedEditorRuntimeAdmission::prepare(profile,eligibility,{"esc"},true,true,true,false);
    check(without.control("esc") && !without.control("esc")->nativeEscWheel,"other platform lacks exception by default");
    const auto originalControls=controls;
    controls=SpeedEditorProfileEdits::assign(controls,"esc","hold_right",{{"unassigned",true}},{},"EditTimeline");
    auto contextual=SpeedEditorRuntimeAdmission::prepare(F::profile(controls),eligibility,{"esc"},true,true,true,true);
    check(contextual.control("esc")->status==SpeedEditorRuntimeAdmission::Status::Unsupported && !contextual.control("esc")->nativeEscWheel,
        "unreachable-now context still blocks mixed native direction capability");
    controls=SpeedEditorProfileEdits::behavior(originalControls,"cut","modifier");
    controls=SpeedEditorProfileEdits::assign(controls,"esc","hold_right",{{"unassigned",true}},"cut","EditTimeline");
    contextual=SpeedEditorRuntimeAdmission::prepare(F::profile(controls),eligibility,{"esc","cut"},true,true,true,true);
    check(!contextual.control("esc")->nativeEscWheel,"active modified context cannot bypass pair requirement");
    controls=originalControls;
    controls=SpeedEditorProfileEdits::assign(controls,"esc","hold_left",{{"unassigned",true}},{});profile=F::profile(controls);
    plan=SpeedEditorRuntimeAdmission::prepare(profile,eligibility,{"esc"},true,true,true,true);
    check(plan.control("esc") && !plan.control("esc")->nativeEscWheel,"mixed direction does not receive capability");
    SpeedEditorReportFilter filter;filter.connect(1);
    check(filter.publish({{49,7,SpeedEditorReportFilter::Role::Actions,false,true}}),"ESC ownership publishes");
    std::array<unsigned char,13> report{{4,49}};
    auto batch=filter.process(1,report.data(),report.size());
    check(batch.accepted && batch.bytes[1]==0 && filter.nativeEscHeld(1),"owned ESC hidden and projection derived");
    // Holding ESC also yields an ambient custom dial to native processing.
    filter.publish({{49,7,SpeedEditorReportFilter::Role::Actions,false,true}},99);
    check(!filter.wheelOwnership(1).token,"native ESC wheel rows yield ambient custom wheel");
    check(projection.publish(1,0x1234,filter.nativeEscHeld(1)),"projection publishes generation");
    MacSpeedEditorEvents::Frame frame{};frame.link=0x1009b0bd4ULL;frame.arguments[1]=557;frame.arguments[3]=1;frame.preserved[2]=0x1234;
    check(SpeedEditorEnqueueLease::suppress(frame,0,gate),"ordinary wheel inhibited for hidden ESC");
    for(const auto selector:{307,605,368}) {frame.arguments[1]=selector;check(!SpeedEditorEnqueueLease::suppress(frame,0,gate),"other selector preserved");}
    frame.arguments[1]=557;frame.link=0x1009b0c08ULL;
    check(!SpeedEditorEnqueueLease::suppress(frame,0,gate),"wrong origin preserved even with557");
    frame.link=0x1009b0bd4ULL;frame.preserved[2]=0x5678;
    check(!SpeedEditorEnqueueLease::suppress(frame,0,gate),"other device preserved");
    filter.publish({});check(filter.nativeEscHeld(1),"profile switch retains physical inhibition");
    report[1]=0;filter.process(1,report.data(),report.size());projection.publish(1,0x1234,filter.nativeEscHeld(1));
    check(!projection.inhibits(0x1234),"physical release restores wheel");
    projection.publish(1,0x1234,true);projection.retire(1);
    check(!projection.inhibits(0x1234) && !projection.publish(1,0x1234,true),"retired generation cannot resurrect");
    check(projection.publish(2,0x1234,false) && !projection.inhibits(0x1234),"reused address starts neutral new generation");
    std::thread reader([&]{for(int i=0;i<10000;++i)(void)projection.inhibits(0x1234);});
    for(int i=0;i<10000;++i)projection.publish(2,0x1234,i%2);reader.join();projection.retire(2);
    std::array<unsigned char,192> nativeDevice{};
    const auto deviceAddress=reinterpret_cast<std::uintptr_t>(nativeDevice.data());
    projection.publish(3,deviceAddress,true);frame.preserved[2]=deviceAddress;
    auto &events=MacSpeedEditorEvents::state();events.slide=0;
    events.originalEnqueue=reinterpret_cast<std::uintptr_t>(&nativeTarget);
    check(SpeedEditorEnqueueLease::installGate(gate),"permanent projection gate installs once");
    check(MacSpeedEditorEvents::prepareCapture() && events.capture.arm(),"observer starts alongside runtime gate");
    auto destination=SpeedEditorEnqueueLease::route(frame);
    reinterpret_cast<void (*)(void *,int,int,int)>(destination)(nullptr,557,1,1);
    check(nativeCalls==0 && events.next.load()==1 && events.entries[0].event.selector==557,
        "gated native dispatch remains observable without firing native action");
    events.capture.disarm();projection.retire(3);
    destination=SpeedEditorEnqueueLease::route(frame);
    reinterpret_cast<void (*)(void *,int,int,int)>(destination)(nullptr,557,1,1);
    check(nativeCalls==1,"unowned native dispatch forwards once after retirement");
    mach_vm_address_t page=0;check(mach_vm_allocate(mach_task_self(),&page,vm_page_size,VM_FLAGS_ANYWHERE)==KERN_SUCCESS,"own data page allocated");
    auto *slot=reinterpret_cast<std::uintptr_t *>(page);*slot=111;
    check(mach_vm_protect(mach_task_self(),page,vm_page_size,FALSE,VM_PROT_READ)==KERN_SUCCESS,"data page read only");
    SpeedEditorEnqueueLease::SharedSlot shared;
    check(shared.acquire(page,111,222).ok() && *slot==222,"first observer acquires slot");
    check(shared.acquire(page,111,222).ok(),"runtime joins same slot");
    check(!shared.acquire(page,111,333).ok(),"different replacement cannot join");
    check(shared.release(true).ok() && *slot==222,"observer stop leaves runtime installed");
    check(shared.release(true).ok() && *slot==111,"last client restores original");
    check(!shared.acquire(page,999,222).ok() && *slot==111,"unexpected original never replaced");
    check(shared.acquire(page,111,222).ok(),"shared slot reacquires after restoration");
    mach_vm_protect(mach_task_self(),page,vm_page_size,FALSE,VM_PROT_READ|VM_PROT_WRITE);*slot=444;
    mach_vm_protect(mach_task_self(),page,vm_page_size,FALSE,VM_PROT_READ);
    check(!shared.acquire(page,111,222).ok(),"joining observer detects competing replacement");
    const auto lost=shared.release(true);
    check(lost.status==NativePointerLease::Status::LostOwnership && *slot==444,"last release preserves competing replacement");
    check(mach_vm_deallocate(mach_task_self(),page,vm_page_size)==KERN_SUCCESS,"own page cleanup");
    std::printf("ESC native wheel: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
