// SPDX-License-Identifier: MIT
#pragma once
#include "runtimeadmissionfixture.h"

namespace OpenGateTest {
template<class Check> void checkRuntimeAdmission(Check check) {
    using namespace Unbound;
    using Plan=SpeedEditorRuntimeAdmission;
    using F=RuntimeAdmissionFixture;
    const auto native=Plan::prepare(SpeedEditorProfile::native(),F::capability,{});
    check(native.valid() && native.eligible().isEmpty() && native.control("cam_1")->status==Plan::Status::Native,"native profile owns no buttons");
    check(!Plan::prepare({},F::capability,{"cam_1"}).valid(),"invalid profile never produces eligible control");
    // Hardware evidence supplies the eligible set; command and key choices are not
    // special-cased by the shared core, including native mode keys reconfigured as actions.
    for(const auto &key:speedEditorControlIds()) {
        if(key=="dial")continue;
        const auto controls=F::complete({},key);
        const auto plan=Plan::prepare(F::profile(controls),F::capability,{key});
        check(plan.valid() && plan.eligible().size()==1 && plan.control(key)->status==Plan::Status::Eligible &&
            plan.control(key)->press.commandId=="someVerifiedCommand","any verified physical button may own arbitrary eligible custom command");
        check(Plan::prepare(F::profile(controls),F::capability,{}).eligible().isEmpty(),"same mapping cannot activate without verified physical key descriptor");
    }
    auto controls=F::complete({},"close_up","unassigned");
    controls=F::complete(controls,"place_on_top","unassigned");
    auto plan=Plan::prepare(F::profile(controls),F::capability,{"close_up","place_on_top"});
    check(plan.eligible().size()==2,"explicit cleared nonpress gestures are no-action just like Disabled");
    auto changed=controls;
    for(const auto &gesture:SpeedEditorProfile::gestures("actions")) {
        if(gesture=="press")continue;
        for(const QJsonObject &assignment:{QJsonObject{},QJsonObject{{"native",true}},QJsonObject{{"command","someVerifiedCommand"}}}) {
            changed=SpeedEditorProfileEdits::assign(controls,"close_up",gesture,assignment,{});
            plan=Plan::prepare(F::profile(changed),F::capability,{"close_up","place_on_top"});
            check(plan.eligible().size()==1 && F::hasIssue(plan.control("close_up"),"other-gesture-must-be-cleared",gesture),
                "missing, Native or custom extra gesture excludes whole button but keeps independent eligible mapping");
        }
    }
    changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{"command","someVerifiedCommand"}},{},"EditTimeline");
    plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"});
    check(F::hasIssue(plan.control("close_up"),"context-overrides-unsupported"),"even identical contextual command excludes key without context equivalence proof");
    plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"},true,true);
    check(plan.control("close_up")->status==Plan::Status::Eligible,"verified contextual capability admits all supported potential assignments");
    auto unsafeContext=SpeedEditorProfileEdits::assign(changed,"close_up","hold",{{"native",true}},{},"EditTimeline");
    plan=Plan::prepare(F::profile(unsafeContext),F::capability,{"close_up"},true,true);
    check(F::hasIssue(plan.control("close_up"),"owned-gesture-native-unavailable","hold"),"native gesture in any potential context rejects whole-button ownership");
    unsafeContext=SpeedEditorProfileEdits::assign(changed,"close_up","press",{{"command","unverified"}},{},"ColorNodes");
    plan=Plan::prepare(F::profile(unsafeContext),F::capability,{"close_up"},true,true);
    check(F::hasIssue(plan.control("close_up"),"gesture-command-unavailable","press"),"unsupported command in inactive context cannot be hidden by current focus");
    changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{"command","someVerifiedCommand"}},"cut");
    plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"});
    check(plan.control("close_up")->status==Plan::Status::Eligible,"retained inactive modifier layer does not block ordinary mapping");
    changed=SpeedEditorProfileEdits::behavior(changed,"cut","modifier");
    plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"});
    check(F::hasIssue(plan.control("close_up"),"modifier-overrides-unsupported"),"active modifier layer remains unsupported until raw chord routing");
    for(const auto &role:QStringList{"mode","modifier"}) {
        changed=SpeedEditorProfileEdits::behavior(controls,"close_up",role);
        plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"});
        check(F::hasIssue(plan.control("close_up"),"button-role-unsupported"),"mode and modifier roles explicitly unsupported");
    }
    for(const auto &state:QStringList{"native","disabled","unassigned"}) {
        changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{state,true}},{});
        plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"});
        check(F::hasIssue(plan.control("close_up"),"custom-single-press-required"),"owned button requires custom press command");
    }
    changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{"command","someVerifiedCommand"},{"increment",5}},{});
    plan=Plan::prepare(F::profile(changed),F::capability,{"close_up"});
    check(F::hasIssue(plan.control("close_up"),"single-press-command-unavailable"),"unsupported command parameters not silently discarded");
    plan=Plan::prepare(F::profile(controls),[](const QJsonObject &){return SpeedEditorRuntimeBindings::CommandCapability{true,"ColorNodegraph",{}};},{"close_up"});
    check(F::hasIssue(plan.control("close_up"),"native-command-context-unsupported"),"native command context rejected independently of Application mapping scope");
    plan=Plan::prepare(F::profile(controls),{}, {"close_up"});
    check(F::hasIssue(plan.control("close_up"),"single-press-command-unavailable"),"missing command verification cannot activate mapping");
    const auto original=Plan::prepare(F::profile(controls),F::capability,{"close_up"});
    controls=SpeedEditorProfileEdits::behavior(controls,"close_up","mode");
    check(original.control("close_up")->status==Plan::Status::Eligible,"plan is immutable snapshot after caller edits profile");
    check(original.control("invented")==nullptr,"unknown control never acquires an admission entry");
}
} // namespace OpenGateTest
