// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorruntimeadmission.h"
#include "../../../src/core/speededitorprofileedits.h"

namespace OpenGateTest {
template<class Check> void checkRuntimeAdmission(Check check) {
    using namespace Unbound;
    using Plan=SpeedEditorRuntimeAdmission;
    const auto profile=[](QJsonObject controls){return QJsonObject{{"id","admission"},{"name","Admission"},{"controls",controls}};};
    const auto capability=[](const QJsonObject &binding) {
        return SpeedEditorRuntimeBindings::CommandCapability{binding.value("command")=="someVerifiedCommand" && binding.size()==1,{},"unsupported-command-or-parameters"};
    };
    const auto complete=[](QJsonObject controls,const QString &key,const QString &noAction="disabled") {
        controls=SpeedEditorProfileEdits::behavior(controls,key,"actions");
        controls=SpeedEditorProfileEdits::assign(controls,key,"press",{{"command","someVerifiedCommand"}},{});
        for(const auto &gesture:SpeedEditorProfile::gestures("actions"))if(gesture!="press")
            controls=SpeedEditorProfileEdits::assign(controls,key,gesture,{{noAction,true}},{});
        return controls;
    };
    const auto hasIssue=[](const Plan::Entry *entry,const QString &code,const QString &gesture=QString()) {
        if(!entry)return false;
        for(const auto &issue:entry->issues)if(issue.code==code && (gesture.isEmpty() || issue.gesture==gesture) && !issue.text.isEmpty())return true;
        return false;
    };
    const auto native=Plan::prepare(SpeedEditorProfile::native(),capability,{});
    check(native.valid() && native.eligible().isEmpty() && native.control("cam_1")->status==Plan::Status::Native,"native profile owns no buttons");
    check(!Plan::prepare({},capability,{"cam_1"}).valid(),"invalid profile never produces eligible control");
    // Hardware evidence supplies the eligible set; command and key choices are not
    // special-cased by the shared core, including native mode keys reconfigured as actions.
    for(const auto &key:speedEditorControlIds()) {
        if(key=="dial")continue;
        const auto controls=complete({},key);
        const auto plan=Plan::prepare(profile(controls),capability,{key});
        if(speedEditorNativeMode(key)) {
            check(hasIssue(plan.control(key),"mode-only"),"physical mode buttons retain native selection");
            continue;
        }
        check(plan.valid() && plan.eligible().size()==1 && plan.control(key)->status==Plan::Status::Eligible &&
            plan.control(key)->press.commandId=="someVerifiedCommand","any verified physical button may own arbitrary eligible custom command");
        check(Plan::prepare(profile(controls),capability,{}).eligible().isEmpty(),"same mapping cannot activate without verified physical key descriptor");
    }
    auto controls=complete({},"close_up","unassigned");
    controls=complete(controls,"place_on_top","unassigned");
    auto plan=Plan::prepare(profile(controls),capability,{"close_up","place_on_top"});
    check(plan.eligible().size()==2,"explicit cleared nonpress gestures are no-action just like Disabled");
    auto changed=controls;
    for(const auto &gesture:SpeedEditorProfile::gestures("actions")) {
        if(gesture=="press")continue;
        for(const QJsonObject &assignment:{QJsonObject{},QJsonObject{{"native",true}},QJsonObject{{"command","someVerifiedCommand"}}}) {
            changed=SpeedEditorProfileEdits::assign(controls,"close_up",gesture,assignment,{});
            plan=Plan::prepare(profile(changed),capability,{"close_up","place_on_top"});
            check(plan.eligible().size()==2,"additional gestures preserve both verified mappings");
        }
    }
    changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{"command","someVerifiedCommand"}},{},"EditTimeline");
    plan=Plan::prepare(profile(changed),capability,{"close_up"});
    check(plan.eligible().size()==1,"verified contextual mapping is eligible");
    changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{"command","someVerifiedCommand"}},"cut");
    plan=Plan::prepare(profile(changed),capability,{"close_up"});
    check(plan.eligible().size()==1,"inactive modifier layers preserve the base mapping");
    changed=SpeedEditorProfileEdits::behavior(changed,"cut","modifier");
    plan=Plan::prepare(profile(changed),capability,{"close_up"});
    check(hasIssue(plan.control("close_up"),"physical-modifier-unverified"),"active modifier needs physical verification");
    for(const auto &role:QStringList{"mode","modifier"}) {
        changed=SpeedEditorProfileEdits::behavior(controls,"close_up",role);
        plan=Plan::prepare(profile(changed),capability,{"close_up"});
        check(plan.eligible().size()==1,"verified mode and modifier roles are eligible");
    }
    for(const auto &state:QStringList{"native","disabled","unassigned"}) {
        changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{state,true}},{});
        plan=Plan::prepare(profile(changed),capability,{"close_up"});
        check(state=="native"?hasIssue(plan.control("close_up"),"native-press-unavailable"):plan.eligible().size()==1,
              "native taps need a delivery path, cleared taps do not");
    }
    changed=SpeedEditorProfileEdits::assign(controls,"close_up","press",{{"command","someVerifiedCommand"},{"increment",5}},{});
    plan=Plan::prepare(profile(changed),capability,{"close_up"});
    check(hasIssue(plan.control("close_up"),"gesture-command-unavailable","press"),"unsupported command parameters not silently discarded");
    plan=Plan::prepare(profile(controls),[](const QJsonObject &){return SpeedEditorRuntimeBindings::CommandCapability{true,"ColorNodegraph",{}};},{"close_up"});
    check(hasIssue(plan.control("close_up"),"native-command-context-unsupported"),"native command context rejected independently of Application mapping scope");
    plan=Plan::prepare(profile(controls),{}, {"close_up"});
    check(hasIssue(plan.control("close_up"),"gesture-command-unavailable","press"),"missing command verification cannot activate mapping");
    const auto original=Plan::prepare(profile(controls),capability,{"close_up"});
    controls=SpeedEditorProfileEdits::behavior(controls,"close_up","mode");
    check(original.control("close_up")->status==Plan::Status::Eligible,"plan is immutable snapshot after caller edits profile");
    check(original.control("invented")==nullptr,"unknown control never acquires an admission entry");
}
} // namespace OpenGateTest
