// SPDX-License-Identifier: MIT
#pragma once
#include "runtimeadmissionfixture.h"
namespace OpenGateTest {
template<class Check> void checkWholeReportAdmission(Check check) {
    using F=RuntimeAdmissionFixture;
    using Plan=SpeedEditorRuntimeAdmission;
    using Role=SpeedEditorRuntimeBindings::Role;
    const auto prepare=[](const QJsonObject &controls,const QSet<QString> &verified) {
        return Plan::prepare(F::profile(controls),F::capability,verified,true,true,true);
    };
    auto controls=F::complete({},"close_up");
    for(const auto &gesture:SpeedEditorProfile::gestures("actions"))
        controls=SpeedEditorProfileEdits::assign(controls,"close_up",gesture,{{"command","someVerifiedCommand"}},{});
    auto plan=prepare(controls,{"close_up"});
    check(plan.control("close_up")->status==Plan::Status::Eligible && plan.control("close_up")->role==Role::Actions &&
        plan.control("close_up")->doublePress && plan.control("close_up")->pairedEdges && plan.control("close_up")->heldWheel,
        "whole report adapter admits all five custom action gestures and publishes detector/wheel metadata");
    for(const auto &state:QStringList{"disabled","unassigned"}) {
        auto cleared=controls;
        for(const auto &gesture:SpeedEditorProfile::gestures("actions"))
            cleared=SpeedEditorProfileEdits::assign(cleared,"close_up",gesture,{{state,true}},{});
        plan=prepare(cleared,{"close_up"});
        check(plan.control("close_up")->status==Plan::Status::Eligible && plan.control("close_up")->heldWheel,
            "fully cleared action key retains ownership including suppressed held wheel directions");
    }
    auto unsafe=SpeedEditorProfileEdits::assign(controls,"close_up","hold_right",{{"native",true}},{});
    plan=prepare(unsafe,{"close_up"});
    check(F::hasIssue(plan.control("close_up"),"owned-gesture-native-unavailable","hold_right"),
        "owned action button cannot leak unresolved native held wheel gesture");
    controls=SpeedEditorProfileEdits::behavior(controls,"cut","modifier");
    // Retained commands under a modifier are dormant even if unsupported or native.
    controls=SpeedEditorProfileEdits::assign(controls,"cut","press",{{"command","unverified"}},{},"ColorNodes");
    plan=Plan::prepare(F::profile(controls),F::capability,{"cut","close_up"},true,false,true);
    check(plan.control("cut")->status==Plan::Status::Eligible && plan.control("cut")->role==Role::Modifier &&
        plan.control("cut")->gestures.isEmpty(),"modifier owns physical token without validating dormant prior actions or contexts");
    controls=SpeedEditorProfileEdits::assign(controls,"close_up","double_press",{{"command","someVerifiedCommand"}},"cut","EditTimeline");
    plan=prepare(controls,{"cut","close_up"});
    check(plan.control("close_up")->status==Plan::Status::Eligible,"active modifier assignment is validated and admitted with eligible physical modifier");
    plan=prepare(controls,{"close_up"});
    check(F::hasIssue(plan.control("close_up"),"modifier-control-unavailable") &&
        F::hasIssue(plan.control("cut"),"physical-control-unverified"),"unavailable modifier rejects dependent rather than silently using normal assignment");
    unsafe=SpeedEditorProfileEdits::assign(controls,"close_up","hold",{{"native",true}},"cut","ColorNodes");
    plan=prepare(unsafe,{"cut","close_up"});
    check(F::hasIssue(plan.control("close_up"),"owned-gesture-native-unavailable","hold"),"native gesture in any active modifier/context combination blocks ownership");
    unsafe=SpeedEditorProfileEdits::assign(controls,"close_up","hold_left",{{"command","unverified"}},"cut","ColorNodes");
    plan=prepare(unsafe,{"cut","close_up"});
    check(F::hasIssue(plan.control("close_up"),"gesture-command-unavailable","hold_left"),"unsupported modified command is checked even outside current context");
    unsafe=SpeedEditorProfileEdits::behavior(unsafe,"cut","actions");
    plan=prepare(unsafe,{"close_up"});
    check(plan.control("close_up")->status==Plan::Status::Eligible,"removed modifier leaves retained unsupported layer inactive");
    auto dormant=SpeedEditorProfileEdits::assign({},"place_on_top","press",{{"command","unverified"}},"cut","EditTimeline");
    plan=prepare(dormant,{});
    check(plan.control("place_on_top")->status==Plan::Status::Native && plan.control("place_on_top")->issues.isEmpty(),
        "Native key with only a removed modifier's scoped assignment remains Native without hardware or command requirements");
    dormant=SpeedEditorProfileEdits::behavior(dormant,"cut","modifier");
    plan=prepare(dormant,{"cut","place_on_top"});
    check(F::hasIssue(plan.control("place_on_top"),"gesture-command-unavailable","press"),
        "restoring the modifier reactivates validation of its retained scoped command");
    auto mode=SpeedEditorProfileEdits::behavior({},"shtl","mode");
    mode=SpeedEditorProfileEdits::assign(mode,"shtl","left",{{"command","someVerifiedCommand"}},{});
    mode=SpeedEditorProfileEdits::assign(mode,"shtl","right",{{"disabled",true}},{});
    plan=prepare(mode,{"shtl"});
    check(plan.valid() && plan.control("shtl")->status==Plan::Status::Eligible && plan.control("shtl")->role==Role::Mode,
        "custom mode supports command left and explicit suppressed right");
    auto modifiedMode=SpeedEditorProfileEdits::behavior(mode,"cut","modifier");
    modifiedMode=SpeedEditorProfileEdits::assign(modifiedMode,"shtl","left",{{"command","someVerifiedCommand"}},"cut","EditTimeline");
    modifiedMode=SpeedEditorProfileEdits::assign(modifiedMode,"shtl","right",{{"unassigned",true}},"cut","EditTimeline");
    plan=prepare(modifiedMode,{"shtl","cut"});
    check(plan.control("shtl")->status==Plan::Status::Eligible,"mode directions support scoped modifier alternatives and explicit clears");
    plan=prepare(modifiedMode,{"shtl"});
    check(F::hasIssue(plan.control("shtl"),"modifier-control-unavailable"),"mode alternative requires eligible physical modifier just like button gestures");
    modifiedMode=SpeedEditorProfileEdits::assign(modifiedMode,"shtl","right",{{"native",true}},"cut","EditTimeline");
    plan=prepare(modifiedMode,{"shtl","cut"});
    check(F::hasIssue(plan.control("shtl"),"owned-gesture-native-unavailable","right"),"owned custom mode cannot leak a native direction from its modifier layer");
    mode=SpeedEditorProfileEdits::assign(mode,"shtl","left",{{"unassigned",true}},{});
    plan=prepare(mode,{"shtl"});check(plan.control("shtl")->status==Plan::Status::Eligible,"mode with both directions cleared remains active suppression");
    mode=SpeedEditorProfileEdits::assign(mode,"shtl","right",{{"native",true}},{});
    plan=prepare(mode,{"shtl"});check(F::hasIssue(plan.control("shtl"),"owned-gesture-native-unavailable","right"),"partially custom mode rejects inherited native direction");
    const auto native=Plan::prepare(SpeedEditorProfile::native(),F::capability,{},true,true,true);
    for(const auto &key:QStringList{"shtl","jog","scrl"})check(native.control(key)->status==Plan::Status::Native &&
        native.control(key)->role==Role::Mode,"unconfigured native wheel mode stays native for native mode exit handling");
    auto chords=SpeedEditorProfileEdits::behavior(controls,"split","modifier");
    SpeedEditorRuntimeBindings bindings(F::profile(chords),F::capability);
    check(bindings.resolve("close_up","press",{}, {"cut","split"}).kind==SpeedEditorRuntimeBindings::Kind::Invalid,
        "admission does not invent precedence for simultaneous modifiers absent from schema");
}
}
