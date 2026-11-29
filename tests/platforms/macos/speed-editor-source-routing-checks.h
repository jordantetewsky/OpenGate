// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/speededitorreportrouting.h"
#include "speed-editor-wheel-mode-fixture.h"

template<class Check,class Report>
void speedEditorSourceRoutingChecks(Unbound::SpeedEditorReportRouting &routing,
        SpeedEditorWheelModeFixtureSupport::Fixture &mode,Check check,Report report) {
    using Routing=Unbound::SpeedEditorReportRouting;
    using Filter=Unbound::SpeedEditorReportFilter;
    const auto drive=[] {CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,true);};
    const auto press=[&](bool held=false) {
        report(0);routing.publish({{4,43,Filter::Role::Actions,held}});report(4);
        const auto ready=routing.takeReady();check(ready.size()==1,"source fixture obtains real filtered physical press");
        return ready.empty()?Filter::Event{}:ready.front().input;
    };
    unsigned scopes=0,completions=0;bool success=false;
    std::shared_ptr<const std::atomic_bool> nativeEligible;
    const Routing::AroundSetter around=[&](const Routing::Source &source,std::function<Routing::ModeResult()> setter,
            std::shared_ptr<const std::atomic_bool> valid,Unbound::MacSpeedEditorNativeModeIntent::Snapshot intent) {
        ++scopes;nativeEligible=valid;
        check(source.current() && reinterpret_cast<std::uintptr_t>(source.context)==mode.device &&
            reinterpret_cast<std::uintptr_t>(source.device)==mode.hid && !mode.locked && valid && valid->load(),
            "source scope receives exact immutable registration without native device lock");
        check(intent.generation==source.generation,"source queue scope receives locked immutable native mode revision");
        return setter();
    };
    const auto completed=[&](Routing::SourceResult result) {++completions;success=result.ok;check(!mode.locked,"source completion runs outside native locks");};
    auto eligible=std::make_shared<std::atomic_bool>(true);auto input=press();report(0);routing.takeReady();
    mode.put(mode.device+0x90,3);
    check(routing.requestNativeJog(input,eligible,false,1,around,completed).ok && scopes==0,
        "resolved tap schedules original source effects after physical release without synchronous native call");
    drive();
    check(scopes==1 && completions==1 && success && mode.notifications==1,
        "retained original HID loop executes one native notification and completes once");
    check(routing.commitNativeJog(input,eligible,false,1).ok && nativeEligible->load(),"completed eligible source commits provisional Jog");
    report(0);check(mode.access().snapshot(mode.device,mode.hid).mode==1,"source completion leaves Native Jog after temporary lease release");
    input=press();report(0);routing.takeReady();mode.put(mode.device+0x90,3);eligible=std::make_shared<std::atomic_bool>(true);
    check(routing.requestNativeJog(input,eligible,false,2,around,completed).ok,"second source preparation scheduled");
    eligible->store(false);drive();
    check(scopes==1 && completions==2 && !success && mode.notifications==1,
        "context eligibility retirement before source-loop execution produces no mode or selector effects");
    eligible=std::make_shared<std::atomic_bool>(true);
    check(routing.requestNativeJog(input,eligible,false,3,around,completed).ok,"source preparation can resume on a new eligible ticket");
    drive();check(success && mode.notifications==2,"new source ticket executes notification once");
    eligible->store(false);check(!routing.commitNativeJog(input,eligible,false,3).ok,"retired context cannot commit provisional native mode");
    bool rolledBack=false;
    check(routing.cancelNativeJog(input.deviceGeneration,3,[&](auto result){rolledBack=result.ok;}).ok,"retired source schedules cleanup on immutable HID loop");
    check(!nativeEligible->load(),"cancel immediately invalidates queued native correspondence without queue locking");
    drive();check(rolledBack && mode.access().snapshot(mode.device,mode.hid).mode==3,"canceled source restores prior Scroll through original mode lease");
    input=press();report(0);routing.takeReady();eligible=std::make_shared<std::atomic_bool>(true);
    routing.requestNativeJog(input,eligible,false,4,around,completed);drive();
    mode.put(mode.device+0x90,3);report(30);report(0);
    check(!nativeEligible->load() && !routing.commitNativeJog(input,eligible,false,4).ok,
        "physical native mode selection atomically retires source queue eligibility and defeats late commit");
    input=press(true);report(0);routing.takeReady();const auto previous=scopes;
    routing.requestNativeJog(input,eligible,true,5,around,completed);drive();
    check(!success && scopes==previous,"Native hold preparation validates actual held wheel lease after physical release");
    {
        input=press();report(0);routing.takeReady();mode.put(mode.device+0x90,3);
        const auto beforeScopes=scopes;const auto beforeNotifications=mode.notifications;
        const auto job=std::make_shared<std::atomic_bool>(true);
        check(routing.requestNativeJog(input,eligible,false,20,around,completed,job).ok,
            "source job is accepted independently from its still-valid physical input");
        job->store(false);drive();
        check(!success && scopes==beforeScopes && mode.notifications==beforeNotifications &&
            mode.access().snapshot(mode.device,mode.hid).mode==3,
            "retired source job performs neither provisional mode change nor native notification");
    }
    for(int boundary=0;boundary<2;++boundary) {
        input=press();report(0);routing.takeReady();
        routing.requestNativeJog(input,eligible,false,6+boundary,around,completed);drive();
        if(boundary)routing.publish({{4,43,Filter::Role::Actions,false}});else routing.invalidateInput();
        check(!nativeEligible->load(),"context or committed-profile boundary synchronously retires queued native mode eligibility");
        rolledBack=false;routing.cancelNativeJog(input.deviceGeneration,6+boundary,[&](auto result){rolledBack=result.ok;});drive();
        check(rolledBack && mode.access().snapshot(mode.device,mode.hid).mode==3,
            "boundary-retired provisional token still restores mode through existing lease cleanup");
    }
    {
        input=press();report(0);routing.takeReady();mode.nativeMode(2);mode.nativeMode(3);mode.nativeMode(3);
        routing.requestNativeJog(input,eligible,false,30,around,completed);drive();
        mode.put(mode.device+0x88,std::uint64_t(1));
        bool acknowledged=false,restored=false;
        routing.cancelNativeJog(input.deviceGeneration,30,[&](auto result){acknowledged=true;restored=result.ok;});drive();
        check(acknowledged && !restored && mode.access().snapshot(mode.device,mode.hid).mode==1,
            "busy native operation reports deferred restoration without claiming cleanup completed");
        mode.put(mode.device+0x88,std::uint64_t(0));
        routing.cancelNativeJog(input.deviceGeneration,30,[&](auto result){restored=result.ok;});drive();
        const auto after=mode.access().snapshot(mode.device,mode.hid);
        check(restored && after.mode==3 && after.scrollAlternate,
            "retry restores exact native Scroll alternate through existing pending mode owner");
    }
    {
        namespace Intent=Unbound::MacSpeedEditorNativeModeIntent;
        input=press();report(0);routing.takeReady();mode.nativeMode(2);
        const auto before=mode.notifications;
        Routing::AroundSetter selecting=[&](const auto &,auto setter,auto,auto) {
            Unbound::MacSpeedEditorNativeFrame::Frame frame{};
            frame.link=Unbound::MacSpeedEditorNativeMutexLease::state().slide.load()+0x1009b22d4ULL;
            frame.preserved[0]=mode.device;frame.preserved[1]=3;
            Intent::observe(frame);mode.nativeMode(3);
            return setter();
        };
        routing.requestNativeJog(input,eligible,false,31,selecting,completed);drive();
        check(!success && mode.notifications==before && mode.access().snapshot(mode.device,mode.hid).mode==3,
            "native selection between source scope and locked setter prevents stale Jog and preserves new native choice");
    }
    routing.publish({});report(0);routing.takeReady();
}
