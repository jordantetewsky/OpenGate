// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
template<class Check> void checkWholeDormantBindings(Check check) {
    using namespace Unbound;
    {
        WholeFixture f;f.profiles->create("Retained inactive modifier");f.clear("cam_9");
        f.assign("cam_9","press","singleAction");
        check(f.profiles->assign("cam_9","press",{{"command","zoomIn"}},"cut","EditTimeline").isEmpty() && f.profiles->save().isEmpty(),
            "save Application command plus retained scoped assignment for inactive modifier");
        check(f.captured==QSet<QString>{"singleAction"},"catalog capture excludes inactive modifier commands in retained contexts");
        f.changeContext({{},{},"native-context-unavailable"});f.report(WholeFixture::buttons({59}));f.drain();
        check(f.calls["singleAction"]==1,"retained inactive modifier context cannot suppress Application command when focus is unavailable");
        f.report(WholeFixture::buttons({}));f.drain();
        f.changeContext({{"EditTimeline"},"timeline-owner",{}});
        check(f.profiles->setBehavior("cut","modifier").isEmpty() && f.profiles->save().isEmpty() &&
            f.captured==QSet<QString>{"singleAction","zoomIn"},"reactivating modifier discovers its retained scoped command");
        f.report(WholeFixture::buttons({59,15}));f.drain();
        check(f.calls["zoomIn"]==1,"reactivated retained modifier dispatches its actual scoped command through raw reports");
        f.report(WholeFixture::buttons({}));f.drain();
        check(f.profiles->setBehavior("cut","actions").isEmpty() && f.profiles->save().isEmpty() &&
            f.captured==QSet<QString>{"singleAction"},"removing modifier again removes dormant command from runtime discovery");
        f.changeContext({{},{},"native-context-unavailable"});f.report(WholeFixture::buttons({59}));f.drain();
        check(f.calls["singleAction"]==2,"Application command resumes without native context after modifier removal");
        check(!f.profiles->current()["controls"].toObject()["cam_9"].toObject()["contexts"].toObject().isEmpty(),
            "runtime ignores dormant mapping without erasing recoverable profile assignments");
    }
    {
        WholeFixture f(false);f.profiles->create("No context provider");f.clear("cam_8");f.assign("cam_8","press","singleAction");
        check(f.profiles->assign("cam_8","press",{{"command","zoomIn"}},"cut","EditTimeline").isEmpty() && f.profiles->save().isEmpty(),
            "save dormant scoped layer with no platform context callback");
        f.report(WholeFixture::buttons({58}));f.drain();
        check(f.mappings.size()==1 && f.calls["singleAction"]==1,"dormant-only contexts do not require unsupported platform context capability");
    }
    {
        WholeFixture f;f.profiles->create("Dormant former actions");
        check(f.profiles->assign("cut","press",{{"command","missingFormerAction"}},{},"EditTimeline").isEmpty() &&
            f.profiles->setBehavior("cut","modifier").isEmpty(),"modifier retains prior contextual action for later restoration");
        f.failCapture=true;check(f.profiles->save().isEmpty(),"save modifier with dormant unavailable former command");
        check(f.captures==0 && !f.runtime->needsRefresh() && f.mappings.size()==1,
            "modifier-only profile bypasses unavailable command catalog and readiness retries");
        check(f.report(WholeFixture::buttons({15}))==WholeFixture::buttons({}),"modifier remains physically owned without former action catalog");
    }
    {
        WholeFixture f;f.profiles->create("Dormant-only native key");f.failCapture=true;
        check(f.profiles->assign("place_on_top","press",{{"command","missingDormantCommand"}},"cut","EditTimeline").isEmpty() &&
            f.profiles->save().isEmpty(),"save retained modifier assignment on otherwise native button");
        check(f.captures==0 && !f.runtime->needsRefresh() && f.mappings.isEmpty(),
            "Native key with only dormant assignments causes no catalog acquisition or retries");
        const auto native=WholeFixture::buttons({5});check(f.report(native)==native,"dormant-only Native button report remains byte-for-byte native");
    }
}
