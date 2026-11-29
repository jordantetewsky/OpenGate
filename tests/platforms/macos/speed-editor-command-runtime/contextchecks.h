// SPDX-License-Identifier: MIT
#pragma once
// Reuses the assembled profile/input/dispatch fixture; assertions cover saved
// context inheritance rather than an isolated second resolver implementation.
template<class Check> void checkContextRuntime(Check check) {
    using namespace Unbound;
    {
        Fixture f(true,true);
        check(f.profiles->create("Context flow").isEmpty() && f.configure("cam_7").isEmpty(),"prepare context profile");
        check(f.profiles->assign("cam_7","press",{{"command","EditTimeline.sharedAction"}},{},"EditTimeline").isEmpty() &&
            f.profiles->assign("cam_7","press",{{"command","ColorNodes.sharedAction"}},{},"ColorNodes").isEmpty() &&
            f.profiles->assign("cam_7","press",{{"command","someOtherAction"}},"cut","ColorNodes").isEmpty() &&
            f.profiles->save().isEmpty(),"save nested context and inactive modifier mappings");
        check(f.capturedIds.contains("EditTimeline.sharedAction") && f.capturedIds.contains("ColorNodes.sharedAction") &&
            !f.capturedIds.contains("someOtherAction") && f.mappings.size()==1,"capture includes active contextual commands and excludes inactive modifier commands");
        const auto reads=f.contextReads;f.runtime->drain();f.runtime->drain();
        check(f.contextReads==reads,"idle poll does not scan native context registry");
        f.press(7);f.runtime->drain();
        check(f.contextualInvocations==QStringList{"EditTimeline.sharedAction"} && f.markerCalls==0,"current timeline overrides Application with full scoped identity");
        f.changeContext({{"ColorNodes"},"color-owner",{}});f.press(7);f.runtime->drain();
        check(f.contextualInvocations.last()=="ColorNodes.sharedAction" && f.contextCalls==2,"same native basename dispatches selected context identity");
        f.changeContext({{},"","native-focus-unavailable"});f.press(7);f.runtime->drain();
        check(f.contextCalls==2 && f.markerCalls==0,"unavailable native context never falls back to Application mapping");
        f.changeContext({{"ColorNodes","ColorNodes"},"invalid",{}});f.press(7);f.runtime->drain();
        check(f.contextCalls==2 && f.markerCalls==0,"invalid native context chain does not dispatch Application fallback");
        f.changeContext({{"ColorNodes"},"color-owner",{}});
        check(f.profiles->assign("cam_7","press",{{"unassigned",true}},{},"ColorNodes").isEmpty() && f.profiles->save().isEmpty(),"clear scoped assignment without reopening");
        f.press(7);f.runtime->drain();check(f.contextCalls==2 && f.markerCalls==0,"explicit scoped clear blocks inherited Application command");
        check(f.profiles->assign("cam_7","press",{{"command","ColorNodes.sharedAction"}},{},"ColorNodes").isEmpty() && f.profiles->save().isEmpty(),"reassign scoped command immediately");
        f.press(7);f.runtime->drain();check(f.contextCalls==3,"new scoped command executes immediately after clear and save");
        f.changeContext({{"MediaPool"},"pool-owner",{}});f.press(7);f.runtime->drain();
        check(f.markerCalls==1,"verified unrelated context inherits Application mapping");
        check(f.profiles->assign("cam_7","press",{{"command","EditTimeline.sharedAction"}},{},"ColorNodes").isEmpty() && f.profiles->save().isEmpty(),"save deliberately distinct mapping scope and command identity");
        f.changeContext({{"ColorNodes"},"color-owner",{}});f.press(7);f.runtime->drain();
        check(f.contextCalls==3 && f.markerCalls==1,"wrong native command context cannot steal same-named action or fall back");
    }
    {
        Fixture f(true,true);f.profiles->create("Pending context switch");f.configure("close_up");
        f.profiles->assign("close_up","double_press",{{"command","EditTimeline.sharedAction"}},{},"EditTimeline");
        f.profiles->assign("close_up","double_press",{{"command","ColorNodes.sharedAction"}},{},"ColorNodes");
        check(f.profiles->save().isEmpty() && f.mappings.size()==1 && f.mappings.first().pairedEdges,"context-only double enables paired recognition");
        f.press(4);f.press(4,false);f.runtime->drain();auto old=f.detectors.last();
        f.context={{"ColorNodes"},"color-owner",{}};old->deliver("double_press");f.runtime->drain();
        check(f.contextCalls==0 && f.markerCalls==0,"focus change cancels queued double from previous context");
        f.press(4);f.runtime->drain();f.detectors.last()->deliver("double_press");f.runtime->drain();
        check(f.contextCalls==1 && f.contextualInvocations.last()=="ColorNodes.sharedAction","fresh press works in new context after pending gesture cancellation");
        old=f.detectors.last();f.context.fingerprint="different-color-owner";old->deliver("double_press");f.runtime->drain();
        check(f.contextCalls==1,"same named context with different native owner cancels pending gesture");
    }
    {
        Fixture f(true,true);f.profiles->create("Reentrant discovery");f.configure("cam_7");
        f.onInspect=[&]{f.onInspect={};f.profiles->select(SpeedEditorProfile::nativeId());};
        check(f.profiles->save().isEmpty() && f.mappings.isEmpty(),"reentrant profile switch during eligibility cannot publish obsolete mappings");
        f.runtime->refresh();check(f.mappings.isEmpty(),"readiness retry preserves newer Native profile");
    }
    {
        Fixture f(true,true);f.profiles->create("Context callback lifetime");f.configure("cam_7");
        f.onContext=[&]{f.onContext={};f.runtime.reset();};
        check(f.profiles->save().isEmpty() && !f.runtime && f.mappings.isEmpty(),
            "context-read callback can destroy coordinator without publishing or writing stale state");
    }

}
