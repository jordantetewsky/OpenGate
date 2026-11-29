// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/speededitorreportrouting.h"
#include "../../../src/platforms/macos/speededitormonitoradapter.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstring>
#include <functional>
#include <pthread.h>
#include "speed-editor-wheel-mode-fixture.h"
#include "speed-editor-source-routing-checks.h"
#include "speed-editor-callback-set-fixture.h"

namespace Unbound {
class SpeedEditorReportRoutingTests {
    using Broker=SpeedEditorReportLease;
    using Routing=SpeedEditorReportRouting;
    inline static std::array<unsigned char,0x3a0> device{};
    alignas(16384) inline static std::array<std::uintptr_t,2048> importPage{};
    inline static IOHIDReportCallback registered=nullptr;
    inline static void *registeredContext=nullptr;
    inline static SpeedEditorCallbackSetFixture callbackSet;
    inline static std::vector<std::vector<unsigned char>> nativeReports;
    inline static std::function<void()> duringNative;
    inline static std::function<void(int)> nativeModeSelection;
    inline static bool argumentsExact=true;
    inline static int registrations=0,closed=0,failures=0;
    inline static int unrelatedReports=0;
    inline static void *sender=reinterpret_cast<void *>(0xabc);
    inline static IOHIDDeviceRef hid=reinterpret_cast<IOHIDDeviceRef>(0x1234);
    static void check(bool value,const char *text) {if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
    template<class T> static void put(std::size_t offset,T value) {std::memcpy(device.data()+offset,&value,sizeof(value));}
    static void originalRegistration(IOHIDDeviceRef actual,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context) {
        callbackSet.registration(callback,context);
        if(callback){++registrations;registered=callback;registeredContext=context;}
        argumentsExact &= actual==hid && buffer==device.data()+0x320 && size==128;
    }
    static void originalReport(void *context,IOReturn result,void *actual,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) {
        argumentsExact &= context==device.data() && result==kIOReturnError && actual==sender && type==kIOHIDReportTypeInput && id==4;
        nativeReports.emplace_back(bytes,bytes+length);
        if(nativeModeSelection && length>=3 && bytes[0]==4 && !bytes[2] && bytes[1]>=28 && bytes[1]<=30) {
            const int mode=bytes[1]-27;
            const auto slide=MacSpeedEditorNativeMutexLease::state().slide.load();
            alignas(16) std::uintptr_t caller[2]{0,slide+0x1009b3958ULL};
            MacSpeedEditorNativeFrame::Frame frame{};frame.frame=reinterpret_cast<std::uintptr_t>(caller);
            frame.link=slide+0x1009b22d4ULL;frame.preserved[0]=reinterpret_cast<std::uintptr_t>(context);frame.preserved[1]=mode;
            MacSpeedEditorNativeModeIntent::observe(frame);nativeModeSelection(mode);
        }
        if(duringNative)duringNative();
    }
    static void unrelatedReport(void *,IOReturn,void *,IOHIDReportType,std::uint32_t,unsigned char *,CFIndex) {++unrelatedReports;}
    static IOReturn originalClose(IOHIDDeviceRef actual,IOOptionBits options) {
        ++closed;argumentsExact &= actual==hid && options==0;
        check(Broker::connections()==0,"generation is retired before native close starts");return kIOReturnSuccess;
    }
    static void connect() {
        auto &reports=MacSpeedEditorReports::state();
        Broker::registration(hid,device.data()+0x320,128,
            reinterpret_cast<IOHIDReportCallback>(reports.slide.load()+0x1009b7a84ULL),device.data(),reports.slide.load()+0x1009afb94ULL);
        // Substitute only the actual native function body; guarded registration,
        // immutable context, callback routing and real pointer lease remain real.
        Broker::broker().sessions[Broker::broker().used-1].callback=&originalReport;
    }
    static void report(std::uint16_t key) {
        std::array<unsigned char,13> bytes{{4}};bytes[1]=key&0xff;bytes[2]=key>>8;
        callbackSet.deliver(kIOReturnError,sender,kIOHIDReportTypeInput,4,bytes.data(),bytes.size());
    }
    static void wheel(unsigned char flags=0) {
        unsigned char bytes[]{3,flags,0,16,0,0,0};
        callbackSet.deliver(kIOReturnError,sender,kIOHIDReportTypeInput,4,bytes,sizeof(bytes));
    }
    // Snapshot buffers belong to individual checks, not the lifetime of run()'s
    // intentionally small HID-worker stack. Keep these copies in bounded frames.
    __attribute__((noinline)) static std::uint16_t activeMode(const Routing &routing) {
        const auto snapshot=routing.activity();
        return snapshot.deviceCount?snapshot.devices[0].activeCustomMode:0;
    }
    __attribute__((noinline)) static QStringList activeModeNames(const Routing &routing) {
        return SpeedEditorNativeMonitor::input(routing.activity()).activeCustomModes;
    }
    static void primeEnqueue() {
        // Substitute native image admission only; the shared pointer broker is real.
        importPage[2]=111;
        check(SpeedEditorEnqueueLease::shared().acquire(reinterpret_cast<std::uintptr_t>(importPage.data()+2),111,222).ok(),
            "fixture owns shared enqueue data slot");
        Routing::wheelGateLease().owned=true;
        importPage[3]=333;
        check(MacSpeedEditorNativeMutexLease::shared().acquire(reinterpret_cast<std::uintptr_t>(importPage.data()+3),333,444).ok(),
            "fixture owns shared native mode intent data slot");
        Routing::modeIntentLease().mutex.owned=true;
        ++MacSpeedEditorNativeMutexLease::state().clients;
    }
public:
    static int run() {
        auto &reports=MacSpeedEditorReports::state();reports.slide=0x200000000ULL;
        reports.originalRegister=reinterpret_cast<std::uintptr_t>(&originalRegistration);
        put(0,reports.slide.load()+0x11d2e94e8ULL);put(0x318,reinterpret_cast<std::uintptr_t>(hid));put(0x2dc,0x1edb);put(0x2e0,0xda0e);
        Broker capture;
        importPage[0]=reinterpret_cast<std::uintptr_t>(&originalRegistration);
        auto &broker=Broker::broker();broker.originalClose=reinterpret_cast<std::uintptr_t>(&originalClose);
        importPage[1]=reinterpret_cast<std::uintptr_t>(&originalClose);
        check(broker.closeLease.acquire(reinterpret_cast<std::uintptr_t>(importPage.data()+1),importPage[1],
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorCloseDevice)).ok(),"fixture acquires shared native-close lease");
        check(broker.lease.acquire(reinterpret_cast<std::uintptr_t>(importPage.data()),importPage[0],
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRegisterReport)).ok(),"fixture acquires real shared pointer lease");
        broker.owners=1;capture.owned=true;
        primeEnqueue();
        Routing routing;
        check(routing.acquire().ok && broker.owners==2,"mapping joins capture's existing registration lease");
        {Routing unrelated;unrelated.release();}
        check(Routing::wheelGateLease().hasLease() && importPage[2]==222,
            "unowned coordinator destruction cannot release active native wheel gate");
        check(routing.publish({{4,41,SpeedEditorReportFilter::Role::Actions,false}}),"publish arbitrary key mapping");
        // Resolve already registered before OpenGate starts: adoption must
        // remove that context rather than add a second path for the same press.
        callbackSet.registration(&originalReport,device.data());
        connect();auto firstContext=registeredContext;
        check(callbackSet.callbacks.size()==1 && !callbackSet.callbacks.count(device.data()),
            "late adoption removes native callback context before adding the mapping callback");
        check(registrations==1 && registered==&OpenGateSpeedEditorRawReport && firstContext!=device.data(),"registration wraps callback with immutable generation context");
        report(4);check(std::strcmp(routing.status(),"waiting-for-neutral-speed-editor-input")==0,
            "registration with custom key already held explicitly asks for neutral input");
        report(0);check(routing.takeReady().empty(),"initial held quarantine does not synthesize commands");
        void *unrelatedContext=&unrelatedReports;
        Broker::registration(hid,device.data()+0x320,128,&unrelatedReport,unrelatedContext,0);
        check(Broker::connections()==1 && callbackSet.callbacks.size()==2,
            "another subscriber on the same device does not retire the mapping registration");
        report(0);check(unrelatedReports==1,"unrelated callback continues to receive its report");
        Broker::registration(hid,device.data()+0x320,128,nullptr,unrelatedContext,0);
        check(Broker::connections()==1 && callbackSet.callbacks.size()==1,
            "unregister removes only the matching callback context");
        routing.publish({});report(29);
        check(nativeReports.back()[1]==29 && routing.takeReady().empty(),
            "native-profile JOG press forwards unchanged on the bounded HID worker stack");
        report(0);routing.publish({{4,41,SpeedEditorReportFilter::Role::Actions,false}});
        check(!routing.activity().observing && Routing::state().activity.snapshot().revision==0,"hidden monitors do not decode physical reports");
        routing.acquireObservation();routing.acquireObservation();
        check(routing.activity().observing && routing.activity().deviceCount==1 && !routing.activity().devices[0].knownInput,
            "first observer discovers existing connection without inventing held state");
        const auto observationEpoch=routing.activity().observationEpoch;
        MacSpeedEditorReports::arm();report(0);
        duringNative=[&]{check(routing.takeReady().empty(),"owned event is invisible during native callback");};
        const auto nativeBefore=nativeReports.size();report(4);duringNative={};
        auto ready=routing.takeReady();
        check(ready.size()==1 && ready.front().input.pressed && ready.front().input.token==41,"owned down becomes ready after native returns");
        check(nativeReports.size()==nativeBefore+1 && nativeReports.back().size()==13 && nativeReports.back()[1]==0 && argumentsExact,"native callback sees exactly one filtered copy and no parallel original press");
        check(routing.activity().devices[0].pressed[0]==4 && routing.activity().devices[0].pulseCount==1,
            "monitor sees original physical key even while native input copy hides it");
        auto trace=MacSpeedEditorReports::drain();
        check(trace.size()==2 && trace.back().bytes[1]==4,"capture records original physical bytes before filtering");
        MacSpeedEditorReports::disarm();
        report(0);ready=routing.takeReady();
        check(ready.size()==1 && !ready.front().input.pressed && MacSpeedEditorReports::drain().empty(),"stopping capture preserves mapped release delivery");
        check(routing.activity().devices[0].pulseCount==1 && !routing.activity().devices[0].pressedCount,
            "quick tap remains visible to both independent observers after release");
        routing.releaseObservation();check(routing.activity().observing,"one hidden monitor does not stop another visible monitor");
        MacSpeedEditorReports::arm();
        check(capture.release().ok() && !capture.pending() && broker.owners==1 && reports.capture.token(),"releasing capture lease neither disarms capture nor removes mapping registration");
        MacSpeedEditorReports::disarm();

        routing.publish({{49,50,SpeedEditorReportFilter::Role::Actions,false,true}});
        duringNative=[&]{check(Routing::inhibitWheel(reinterpret_cast<std::uintptr_t>(device.data())),
            "native callback sees ESC physical inhibition before forwarding returns");};
        report(49);duringNative={};
        check(nativeReports.back()[1]==0 && routing.takeReady().size()==1,
            "ESC custom press emitted while native ESC edge remains hidden");
        wheel();check(nativeReports.back().size()==7 && routing.takeReady().empty(),
            "Native ESC wheel report forwards exactly once without custom wheel command");
        routing.publish({});check(Routing::inhibitWheel(reinterpret_cast<std::uintptr_t>(device.data())),
            "profile publication does not prematurely remove physical ESC wheel gate");
        report(0);check(!Routing::inhibitWheel(reinterpret_cast<std::uintptr_t>(device.data())),
            "actual physical ESC release clears gate");
        routing.publish({{4,41,SpeedEditorReportFilter::Role::Actions,false}});
        report(4);connect();
        check(callbackSet.callbacks.size()==1 && !callbackSet.callbacks.count(firstContext),
            "replacement unregisters the retired callback context instead of accumulating callbacks");
        check(registeredContext!=firstContext && Broker::connections()==1,"reconnect replaces active generation without reusing callback context");
        check(routing.activity().deviceCount==2 && !routing.activity().devices[0].connected && routing.activity().devices[1].connected,
            "monitor retires old registration and distinguishes reconnect generation");
        check(routing.takeReady().empty(),"reconnect cancels previous generation's queued event");
        std::array<unsigned char,13> late{{4}};const auto beforeLate=nativeReports.size();
        broker.sessions[0].context=nullptr; // Simulate an invalidated native owner after retirement.
        OpenGateSpeedEditorRawReport(firstContext,kIOReturnError,sender,kIOHIDReportTypeInput,4,late.data(),late.size());
        check(routing.takeReady().empty() && nativeReports.size()==beforeLate,
            "late retired callback neither emits assignment nor calls invalid native context");
        OpenGateSpeedEditorRawReport(reinterpret_cast<void *>(1),kIOReturnError,sender,kIOHIDReportTypeInput,4,late.data(),late.size());
        check(nativeReports.size()==beforeLate,"unknown wrapper context is discarded without a native dereference");
        routing.releaseObservation();report(0);
        check(!routing.activity().observing && Routing::state().activity.snapshot().revision==0,"last hidden monitor clears snapshots and stops decoding");
        routing.acquireObservation();check(routing.activity().observationEpoch>observationEpoch,"reopened monitors can reset seen pulse sequence using observation epoch");
        report(0);report(4);ready=routing.takeReady();
        check(ready.size()==1 && ready.front().input.deviceGeneration==2,"new generation maps only after neutral baseline");
        report(0);routing.takeReady();
        duringNative=[&]{routing.publish({{4,42,SpeedEditorReportFilter::Role::Actions,false}});};
        report(4);duringNative={};
        check(routing.takeReady().empty(),"profile change inside native callback cancels the unfinished old batch");
        report(0);report(4);ready=routing.takeReady();
        check(ready.size()==1 && ready.front().input.token==42,"replacement mapping starts on fresh physical press");
        const auto beforeBoundary=ready.front();routing.invalidateInput();
        check(!routing.current(beforeBoundary),"context boundary invalidates an already taken raw request");
        report(0);check(routing.takeReady().empty(),"context boundary hides old release without creating a new native edge");
        duringNative=[&]{routing.invalidateInput();};report(4);duringNative={};
        check(routing.takeReady().empty(),"context boundary during native forwarding retires unfinished report ticket");
        report(0);report(4);routing.invalidateInput();
        check(routing.takeReady().empty(),"context boundary clears completed but undrained raw report");
        report(0);report(4);ready=routing.takeReady();
        check(ready.size()==1 && ready.front().input.token==42,
            "same committed mapping handles fresh press after boundary without republication");
        check(!routing.release() && importPage[0]==reinterpret_cast<std::uintptr_t>(&originalRegistration),"release restores shared import but retains suppression for old held key");
        report(0);check(routing.takeReady().empty() && routing.release(),"pinned callback drains old release after coordinator release");
        check(importPage[1]==reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorCloseDevice),
            "registered native contexts retain close interception after both feature owners release");
        check(broker.lease.acquire(reinterpret_cast<std::uintptr_t>(importPage.data()),importPage[0],
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRegisterReport)).ok(),"fixture reestablishes guarded shared import");
        broker.owners=1;capture.owned=true;
        primeEnqueue();
        check(routing.acquire().ok,"mapping can reacquire the retained shared broker");
        SpeedEditorWheelModeFixtureSupport::Fixture modeFixture(reinterpret_cast<std::uintptr_t>(device.data()),
            reinterpret_cast<std::uintptr_t>(hid),check);
        modeFixture.put(modeFixture.device+0xa8,2.5);auto modeAccess=modeFixture.access();
        Routing::state().wheel=SpeedEditorWheelOverride(&modeAccess);
        nativeModeSelection=[&](int mode){modeFixture.nativeMode(mode);};
        routing.publish({{4,43,SpeedEditorReportFilter::Role::Actions,true}});put(0xa8,2.5);
        report(4);routing.takeReady();wheel();ready=routing.takeReady();
        check(ready.size()==1 && ready.front().input.kind==SpeedEditorReportFilter::Kind::Wheel &&
            ready.front().input.wheelUnits==4096 && ready.front().jogScale==2.5 && nativeReports.back().empty(),
            "owned wheel captures native Jog scale and raw units before forwarding empty native payload");
        check(activeMode(routing)==0,"verified held-wheel override is not shown as a persistent custom mode");
        put(0xa8,10.0);check(ready.front().jogScale==2.5 && routing.current(ready.front()),"queued wheel retains creation-time calibration");
        wheel(1);check(routing.takeReady().empty() && std::strcmp(routing.failure(),"unsupported-native-absolute-wheel-mode")==0 && nativeReports.back().empty(),
            "absolute native reports remain suppressed and explicit until relative-mode activation is proven");
        report(0);
        check(modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==2,"custom held-wheel release restores previous native mode");
        routing.publish({{4,43,SpeedEditorReportFilter::Role::Mode,false}});report(4);report(0);routing.takeReady();
        check(modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==1,"custom mode stays in relative Jog after release");
        check(activeMode(routing)==4,"monitor projects active custom mode only after native override succeeds");
        check(activeModeNames(routing)==QStringList{"close_up"},
            "monitor platform adapter preserves verified mode identity without interpreting raw presses");
        report(44); // Unowned native Audio Level takes priority over the custom mode.
        check(activeMode(routing)==0,"native held operation removes active custom mode from snapshot");
        check(modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==2,"native held key restores saved mode before original callback");
        modeFixture.put(modeFixture.device+0x88,std::uint64_t(1));
        duringNative=[&]{modeFixture.put(modeFixture.device+0x88,std::uint64_t(0));};
        report(0);duringNative={};
        check(modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==1,"native release resumes custom mode only after original clears pressed state");
        check(activeMode(routing)==4,"verified native release restores active custom mode snapshot");
        wheel(1);check(routing.takeReady().empty() && !*routing.failure(),"in-flight absolute report is suppressed during known relative transition");
        check(activeMode(routing)==4,
            "acknowledged selected mode remains active while old absolute reports drain without commands");
        wheel();ready=routing.takeReady();check(ready.size()==1,"first relative report exits transition and becomes dispatchable");
        duringNative=[&]{modeFixture.put(modeFixture.device+0x90,3);};
        report(30);duringNative={};report(0);
        check(modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==3,"explicit native Scroll discards saved override instead of undoing user's mode choice");
        check(activeMode(routing)==0,"native Scroll clears displayed custom mode without inferring native LED state");
        routing.publish({{4,43,SpeedEditorReportFilter::Role::Mode,false}});report(4);report(0);routing.takeReady();
        routing.publish({});report(0);
        check(modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==3,"profile clear restores remembered native mode on next callback");
        check(activeMode(routing)==0,"profile publication clears active mode snapshot");
        speedEditorSourceRoutingChecks(routing,modeFixture,check,report);
        modeFixture.writeSucceeds=false;
        routing.publish({{4,43,SpeedEditorReportFilter::Role::Mode,false}});report(4);report(0);routing.takeReady();
        check(activeMode(routing)==0,"failed native hardware override cannot display a custom mode as active");
        modeFixture.writeSucceeds=true;
        routing.publish({{4,43,SpeedEditorReportFilter::Role::Mode,false}});report(4);report(0);routing.takeReady();
        for(int i=0;i<17;++i)wheel(1);
        check(std::strcmp(routing.failure(),"unsupported-native-absolute-wheel-mode")==0 && routing.takeReady().empty(),
            "relative transition has a bounded absolute-report budget and never dispatches absolute units");
        check(activeMode(routing)==0,"relative-mode failure clears displayed active mode");
        check(routing.publish({{4,43,SpeedEditorReportFilter::Role::Actions,false}}),"republish after release");
        for(int i=0;i<65;++i)report(i%2==0?4:0);
        check(std::strcmp(routing.failure(),"report-delivery-capacity-exceeded")==0 && routing.takeReady().empty(),"bounded delivery overflow pauses commands without untracked publication");
        report(0);check(nativeReports.back()[1]==0,"overflow retains suppression through owned release");
        routing.publish({{4,44,SpeedEditorReportFilter::Role::Actions,false}});report(4);
        put(0x288,static_cast<unsigned char>(1));
        check(routing.takeReady().empty(),"native closing flag cancels queued event before device close");
        put(0x288,static_cast<unsigned char>(0));report(0);routing.takeReady();
        routing.publish({{4,44,SpeedEditorReportFilter::Role::Actions,false}});report(4);
        const auto sourceInput=routing.takeReady().front().input;report(0);routing.takeReady();
        modeFixture.put(modeFixture.device+0x90,3);
        auto sourceEligible=std::make_shared<std::atomic_bool>(true);bool preparedSource=false,cleanupDone=false,queuedDone=false;
        routing.requestNativeJog(sourceInput,sourceEligible,false,700,
            [](const auto &,auto setter,auto,auto){return setter();},[&](auto result){preparedSource=result.ok;});
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,true);
        check(preparedSource && modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==1,
            "shutdown fixture begins actual provisional native mode before runtime release");
        unsigned queuedCalls=0;
        SpeedEditorReportLease::performOnGeneration(sourceInput.deviceGeneration,sourceEligible,
            [&](const auto &){++queuedCalls;return SpeedEditorReportLease::SourceResult{true,""};},
            [&](auto result){queuedDone=!result.ok;});
        routing.release();capture.release();
        check(broker.owners==0 && importPage[0]==reinterpret_cast<std::uintptr_t>(&originalRegistration),
            "all feature owners release registration while native close guard remains active");
        check(queuedDone && queuedCalls==0,"last-owner release acknowledges queued source cancellation without running its native body");
        check(routing.cancelNativeJog(sourceInput.deviceGeneration,700,[&](auto result){cleanupDone=result.ok;}).ok,
            "cleanup-only source work remains schedulable after the runtime releases its last feature owner");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,true);
        check(cleanupDone && modeAccess.snapshot(modeFixture.device,modeFixture.hid).mode==3,
            "runtime destruction restores provisional mode through retained registration without another HID report");
        check(importPage[3]==333 && !Routing::modeIntentLease().pending(),
            "mode intent lease remains through restoration then releases its shared native slot");
        unsigned retiredCleanupCalls=0,retiredCleanupAcks=0;
        check(Broker::performCleanupOnGeneration(sourceInput.deviceGeneration,[&](const auto &){++retiredCleanupCalls;return Broker::SourceResult{true,""};},
            [&](auto result){if(result.ok)++retiredCleanupAcks;}).ok,"cleanup can be queued immediately before native source retirement");
        const auto beforeClose=nativeReports.size();
        check(OpenGateSpeedEditorCloseDevice(hid,0)==kIOReturnSuccess && closed==1,"native close with no feature owners still retires context and forwards once");
        check(retiredCleanupAcks==1 && !retiredCleanupCalls,"native retirement acknowledges queued cleanup once without accessing retired source");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,true);
        check(retiredCleanupAcks==1 && !retiredCleanupCalls,"late CF delivery cannot repeat retired cleanup acknowledgment");
        check(routing.activity().deviceCount==1 && !routing.activity().devices[0].connected,
            "device close updates read-only activity without an armed trace");
        routing.releaseObservation();
        broker.sessions[1].context=nullptr;
        report(0);check(nativeReports.size()==beforeClose && routing.takeReady().empty(),"closed session never forwards through destroyed native owner");
        routing.release();capture.release();
        check(importPage[1]==reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorCloseDevice),"published callback contexts retain process-lifetime close guard");
        check(argumentsExact,"every original native call preserves context, error, sender, type and report id");
        std::printf("speed editor report routing failures=%d\n",failures);return failures?1:0;
    }
};
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    // HID callbacks run on a worker thread, not the main thread's larger stack.
    // Exercise the real broker/filter path, including native forwarding and overflow.
    pthread_attr_t attributes;
    if(pthread_attr_init(&attributes))return 1;
    if(pthread_attr_setstacksize(&attributes,512*1024)) {pthread_attr_destroy(&attributes);return 1;}
    int result=1;pthread_t worker;
    const auto started=pthread_create(&worker,&attributes,[](void *output)->void * {
        *static_cast<int *>(output)=Unbound::SpeedEditorReportRoutingTests::run();return nullptr;
    },&result);
    pthread_attr_destroy(&attributes);
    if(started || pthread_join(worker,nullptr))return 1;
    return result;
}
