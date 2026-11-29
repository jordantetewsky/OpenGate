// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/speededitorreportlease.h"
#include "../../../src/core/speededitorhidreports.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstring>
#include <thread>

#include "speed-editor-report-fixture.h"
#include "speed-editor-adoption-checks.h"
#include "speed-editor-callback-set-fixture.h"
#include "speed-editor-runloop-task-checks.h"

namespace {
using namespace Unbound;
using namespace Unbound::MacSpeedEditorReports;
std::array<unsigned char,0x3a0> device{};
unsigned forwarded=0,registrations=0;IOHIDReportCallback registered=nullptr;void *registeredContext=nullptr;
void *expectedContext=nullptr,*expectedSender=nullptr;unsigned char *expectedBytes=nullptr;
IOHIDDeviceRef expectedDevice=nullptr;bool exact=true;
SpeedEditorCallbackSetFixture callbackSet;
void nativeReport(void *context,IOReturn result,void *sender,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) {
    ++forwarded;exact=exact && context==expectedContext && sender==expectedSender && bytes==expectedBytes &&
        result==kIOReturnError && type==kIOHIDReportTypeInput && id==4 && length==13;
}
void nativeRegistration(IOHIDDeviceRef actualDevice,unsigned char *buffer,CFIndex length,IOHIDReportCallback callback,void *context) {
    callbackSet.registration(callback,context);
    if(callback){++registrations;registered=callback;registeredContext=context;}
    exact=exact && actualDevice==expectedDevice && buffer==device.data()+0x320 && length==128 &&
        (!callback || (callback==&OpenGateSpeedEditorRawReport?context!=device.data():context==device.data()));
}
template<class T> void put(std::size_t offset,T value) {std::memcpy(device.data()+offset,&value,sizeof(value));}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);int failures=0;
    const auto check=[&](bool value,const char *name){if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    speedEditorRunLoopTaskChecks(check);
    Ring<4> ring;Event input,output;
    for(unsigned i=0;i<4;++i){input.reportID=i;check(ring.push(input),"bounded ring accepts capacity");}
    check(!ring.push(input),"full ring refuses overwrite");
    for(unsigned i=0;i<4;++i)check(ring.pop(output) && output.reportID==i,"ring preserves FIFO data");
    check(!ring.pop(output),"empty ring reports empty");
    for(unsigned i=0;i<32;++i){input.reportID=i;check(ring.push(input) && ring.pop(output) && output.reportID==i,"ring reuses drained slots safely");}
    auto concurrent=std::make_unique<Ring<8192>>();std::atomic<unsigned> successes{0};
    std::thread a([&]{for(unsigned i=0;i<2000;++i){Event e;e.reportID=i;if(concurrent->push(e))++successes;}});
    std::thread b([&]{for(unsigned i=0;i<2000;++i){Event e;e.reportID=2000+i;if(concurrent->push(e))++successes;}});
    a.join();b.join();std::array<bool,4000> seen{};unsigned popped=0;
    while(concurrent->pop(output)){check(output.reportID<seen.size() && !seen[output.reportID],"concurrent producers never duplicate or overwrite");if(output.reportID<seen.size())seen[output.reportID]=true;++popped;}
    check(popped==successes.load(),"every successfully admitted concurrent report drains");

    auto &s=state();s.slide=0x200000000ULL;s.originalRegister=reinterpret_cast<std::uintptr_t>(&nativeRegistration);
    const auto object=reinterpret_cast<std::uintptr_t>(device.data());expectedDevice=reinterpret_cast<IOHIDDeviceRef>(0x12345678ULL);
    put(0,std::uintptr_t(s.slide.load()+0x11d2e94e8ULL));put(0x318,reinterpret_cast<std::uintptr_t>(expectedDevice));put(0x2dc,0x1edb);put(0x2e0,0xda0e);
    const auto native=reinterpret_cast<IOHIDReportCallback>(s.slide.load()+0x1009b7a84ULL);const auto caller=s.slide.load()+0x1009afb94ULL;
    arm();SpeedEditorNativeReportTests::registrationAdmission(true);
    check(SpeedEditorReportLease::matches(expectedDevice,device.data()+0x320,128,native,device.data(),caller),"exact native Speed Editor registration recognized");
    check(!SpeedEditorReportLease::matches(expectedDevice,device.data()+0x320,128,native,device.data(),caller+4),"other registration callers never intercepted");
    check(!SpeedEditorReportLease::matches(expectedDevice,device.data()+0x320,127,native,device.data(),caller),"unexpected native buffer size rejected");
    put(0x2e0,0xda11);check(!SpeedEditorReportLease::matches(expectedDevice,device.data()+0x320,128,native,device.data(),caller),"Replay Editor registration untouched");put(0x2e0,0xda0e);
    SpeedEditorReportLease::registration(expectedDevice,device.data()+0x320,128,native,device.data(),caller);
    check(registrations==1 && registered==&OpenGateSpeedEditorRawReport && stats().registrations==1 && exact,"only callback changes and original registration runs once");
    check(registeredContext!=device.data(),"wrapped registration receives immutable session context");
    disarm();SpeedEditorReportLease::registration(expectedDevice,device.data()+0x320,128,native,device.data(),caller);
    check(registrations==2 && registered==&OpenGateSpeedEditorRawReport && stats().registrations==2,
        "registration ownership continues independently of capture arming");
    SpeedEditorNativeReportTests::registrationAdmission(false);
    SpeedEditorReportLease::registration(expectedDevice,device.data()+0x320,128,native,device.data(),caller);
    check(registrations==3 && registered==native,"registration without any owner forwards untouched");

    SpeedEditorNativeReportTests::registrationAdmission(true);
    SpeedEditorReportLease::registration(expectedDevice,device.data()+0x320,128,native,device.data(),caller);
    SpeedEditorNativeReportTests::callback(registeredContext,&nativeReport);
    std::array<unsigned char,13> bytes{{4,43,0}};
    expectedContext=device.data();expectedSender=reinterpret_cast<void *>(0x1234);expectedBytes=bytes.data();
    arm();OpenGateSpeedEditorRawReport(registeredContext,kIOReturnError,expectedSender,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
    auto events=drain();check(events.size()==1 && events[0].bytes[1]==43 && events[0].device==object && events[0].result==int(kIOReturnError),"raw mode/hold key identity and callback errors retained");
    check(forwarded==1 && exact,"native report forwarded once with every argument unchanged");
    disarm();OpenGateSpeedEditorRawReport(registeredContext,kIOReturnError,expectedSender,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
    check(forwarded==2 && exact && drain().empty(),"pinned forwarding callback remains transparent after capture stop");
    arm();unsigned char dial[]{3,0,0,0,0,0,0};for(unsigned i=0;i<32770;++i)record(device.data(),0,kIOHIDReportTypeInput,3,dial,sizeof(dial));
    record(device.data(),0,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
    auto flooded=drain();check(std::any_of(flooded.begin(),flooded.end(),[](const auto &e){return e.reportID==4;}) && stats().dialDrops==2 && stats().buttonDrops==0,"wheel flood cannot exhaust button report reservation");
    while(!drain().empty()){}
    std::array<unsigned char,129> oversized{};oversized[0]=4;record(device.data(),0,kIOHIDReportTypeInput,4,oversized.data(),oversized.size());
    events=drain();check(events.size()==1 && events[0].copied==128 && events[0].length==129 && stats().oversize==1,"oversized reports are explicitly marked, bounded to128 copied bytes");
    record(device.data(),0,kIOHIDReportTypeInput,4,nullptr,13);events=drain();check(events.size()==1 && events[0].copied==0 && stats().copyFailures==1,"unreadable input is counted without dereference crash");
    disarm();check(stats().writers==0,"all raw writers leave before final drain");
    const auto before=stats().recorded;std::atomic<bool> started{false};arm();
    std::thread racing([&]{started=true;for(unsigned i=0;i<20000;++i)record(device.data(),0,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());});
    while(!started.load())std::this_thread::yield();disarm();
    auto stopped=stats();while(stopped.writers) {std::this_thread::yield();stopped=stats();}
    racing.join();check(stats().recorded==stopped.recorded,"no admitted writer commits after stopped writer snapshot");
    std::size_t consumed=0;for(auto chunk=drain();!chunk.empty();chunk=drain())consumed+=chunk.size();
    check(consumed==stopped.recorded-before,"disarm races retain every admitted raw report for final drain");
    speedEditorAdoptionChecks(s.slide.load(),object,check,[&] {
        const auto beforeRegistration=registrations,beforeForward=forwarded;
        SpeedEditorReportLease::registration(expectedDevice,device.data()+0x320,128,native,device.data(),caller);
        check(registrations==beforeRegistration+1 && registered==&OpenGateSpeedEditorRawReport,"adoption uses existing broker and forwards native registration once");
        SpeedEditorNativeReportTests::callback(registeredContext,&nativeReport);
        OpenGateSpeedEditorRawReport(registeredContext,kIOReturnError,expectedSender,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
        check(forwarded==beforeForward+1 && exact,"adopted connection forwards original native callback exactly once");
    });
    const auto retiredContext=registeredContext;
    const auto generations=SpeedEditorReportLease::activeGenerations();
    const auto generation=generations.values[generations.count-1];
    auto eligible=std::make_shared<std::atomic_bool>(true);unsigned sourceCalls=0,sourceCompletions=0;std::function<bool()> borrowedCurrent;
    const auto sourceWork=[&](const SpeedEditorReportLease::Source &source) {
        ++sourceCalls;check(source.current() && source.generation==generation && source.context==device.data() && source.device==expectedDevice,
            "scheduled source work retains actual report generation, context, HID and runloop");
        borrowedCurrent=source.current;
        return SpeedEditorReportLease::SourceResult{true,""};
    };
    check(SpeedEditorReportLease::performOnGeneration(generation,eligible,sourceWork,[&](auto result){++sourceCompletions;check(result.ok,"live source completes successfully");}).ok && sourceCalls==0,
        "immutable source scheduling defers work to registration runloop");
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,true);
    check(sourceCalls==1 && sourceCompletions==1,"one source task executes and completes once");
    check(borrowedCurrent && !borrowedCurrent(),"borrowed source current check retires before callback scope unlocks");
    check(SpeedEditorReportLease::performOnGeneration(generation,eligible,sourceWork,[&](auto result){++sourceCompletions;check(!result.ok,"retired source completion reports unavailable");}).ok,
        "pending source retirement fixture schedules work before unregister");
    const auto beforeUnregister=forwarded;
    SpeedEditorReportLease::registration(expectedDevice,device.data()+0x320,128,nullptr,device.data(),caller);
    check(callbackSet.callbacks.empty() && SpeedEditorReportLease::connections()==0,
        "native unregister removes the wrapped context as well as the original context");
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,true);
    check(sourceCalls==1 && sourceCompletions==2,"retired queued source never dereferences old native context or invokes work");
    OpenGateSpeedEditorRawReport(retiredContext,kIOReturnError,expectedSender,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
    check(forwarded==beforeUnregister,"delivery snapshot retained before unregister cannot call retired native state");
    std::printf("speed editor native report failures=%d\n",failures);return failures?1:0;
}
