// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorruntimebindings.h"
#include "../../../src/core/speededitorprofileedits.h"

namespace OpenGateTest {
template<class Check> void checkRuntimeBindings(Check check) {
    using namespace Unbound;
    using Runtime=SpeedEditorRuntimeBindings;
    using Kind=Runtime::Kind;
    const QJsonObject zoom{{"command","viewZoomSubZoomOut"}};
    const auto profile=[](const QJsonObject &controls) {
        return QJsonObject{{"id","runtime-test"},{"name","Runtime test"},{"controls",controls}};
    };
    const auto supported=[](const QJsonObject &value) {
        return Runtime::CommandCapability{value.value("command")=="viewZoomSubZoomOut",{}, {}};
    };
    Runtime native(SpeedEditorProfile::native());
    check(native.valid() && native.resolve("cam_1","press").kind==Kind::Native,"native snapshot is valid and inherits native actions");
    for(const auto &key:speedEditorControlIds()) {
        const auto gesture=SpeedEditorProfile::defaultBehavior(key)=="mode"?"left":"press";
        auto controls=SpeedEditorProfileEdits::assign({},key,gesture,zoom,{});
        Runtime runtime(profile(controls),supported);const auto binding=runtime.resolve(key,gesture);
        check(runtime.valid() && binding.kind==Kind::Command && binding.commandSupported && binding.commandId==zoom["command"].toString(),
            "every physical control accepts the same command through its own assignment");
    }
    auto controls=SpeedEditorProfileEdits::assign({},"cam_1","press",zoom,{});
    const QJsonObject pageCommand{{"command","page-command"}},panelCommand{{"command","EditTimeline.nudge"}};
    controls=SpeedEditorProfileEdits::assign(controls,"cam_1","press",pageCommand,{},"EditPage");
    controls=SpeedEditorProfileEdits::assign(controls,"cam_1","press",panelCommand,{},"EditTimeline");
    Runtime scoped(profile(controls),supported);
    check(scoped.resolve("cam_1","press",{"EditTimeline","EditPage"}).commandId=="EditTimeline.nudge","explicit panel outranks page and application");
    check(scoped.resolve("cam_1","press",{"EditPage","EditTimeline"}).commandId=="page-command","resolver obeys supplied order rather than inventing context hierarchy");
    check(scoped.resolve("cam_1","press",{"UnknownPanel","EditPage"}).assignmentContext=="EditPage","missing panel falls back to page");
    check(scoped.resolve("cam_1","press",{"UnknownPanel"}).commandId==zoom["command"].toString(),"missing contexts fall back to Application");
    check(scoped.resolve("cam_1","double_press",{"EditTimeline"}).kind==Kind::Native,"unmapped gesture retains native independently");
    for(const auto &state:QStringList{"native","disabled","unassigned"}) {
        auto changed=SpeedEditorProfileEdits::assign(controls,"cam_1","press",{{state,true}},{},"EditTimeline");
        const auto binding=Runtime(profile(changed),supported).resolve("cam_1","press",{"EditTimeline","EditPage"});
        const auto expected=state=="native"?Kind::Native:state=="disabled"?Kind::Disabled:Kind::Unassigned;
        check(binding.kind==expected && binding.explicitAssignment && binding.assignmentContext=="EditTimeline" && binding.commandId.isEmpty(),
            "explicit native, disabled and unassigned each terminate inheritance");
    }
    controls=SpeedEditorProfileEdits::behavior(controls,"cut","modifier");
    controls=SpeedEditorProfileEdits::assign(controls,"cam_1","press",{{"command","modifier-app"}},"cut");
    Runtime modified(profile(controls));
    auto binding=modified.resolve("cam_1","press",{"EditTimeline","EditPage"},{"cut"});
    check(binding.commandId=="modifier-app" && binding.modifier=="cut" && binding.assignmentContext.isEmpty(),
        "Application modifier assignment outranks ordinary panel binding as editor preview specifies");
    controls=SpeedEditorProfileEdits::assign(controls,"cam_1","press",{{"disabled",true}},"cut","EditTimeline");
    check(Runtime(profile(controls)).resolve("cam_1","press",{"EditTimeline"},{"cut"}).kind==Kind::Disabled,
        "explicit modifier panel disable terminates fallback");
    controls=SpeedEditorProfileEdits::assign(controls,"cam_1","double_press",zoom,{});
    binding=Runtime(profile(controls)).resolve("cam_1","double_press",{"EditTimeline"},{"cut"});
    check(binding.commandId==zoom["command"].toString() && binding.modifier.isEmpty(),"unmapped modifier gesture inherits ordinary gesture");
    controls=SpeedEditorProfileEdits::behavior(controls,"cut","actions");
    binding=Runtime(profile(controls)).resolve("cam_1","press",{"EditTimeline"},{"cut"});
    check(binding.commandId=="EditTimeline.nudge" && binding.modifier.isEmpty(),"retained layers cannot activate after key ceases being modifier");
    controls=SpeedEditorProfileEdits::assign(controls,"cut","press",zoom,{});
    controls=SpeedEditorProfileEdits::behavior(controls,"cut","modifier");
    check(Runtime(profile(controls)).resolve("cut","press").kind==Kind::RoleOnly,"modifier role suppresses its retained ordinary gesture");
    controls=SpeedEditorProfileEdits::behavior(controls,"dis","modifier");
    check(Runtime(profile(controls)).resolve("cam_1","press",{},{"cut","dis"}).kind==Kind::Invalid,
        "simultaneous modifier combination without schema meaning is rejected");
    auto mode=SpeedEditorProfileEdits::behavior({},"ripl_owr","mode");
    mode=SpeedEditorProfileEdits::behavior(mode,"cut","modifier");
    mode=SpeedEditorProfileEdits::assign(mode,"ripl_owr","left",zoom,{});
    mode=SpeedEditorProfileEdits::assign(mode,"ripl_owr","right",panelCommand,"cut","EditTimeline");
    Runtime wheel(profile(mode));
    check(wheel.resolve("ripl_owr","left").role==Runtime::Role::Mode && wheel.resolve("ripl_owr","left").commandId==zoom["command"].toString(),"any button can own directional mode assignments");
    check(wheel.resolve("ripl_owr","right",{"EditTimeline"},{"cut"}).commandId==panelCommand["command"].toString(),"directional mode resolves context and modifier");
    check(wheel.resolve("ripl_owr","press").kind==Kind::Invalid,"mode activation is not mistaken for a command gesture");

    const QJsonObject detailed{{"command","ColorNodegraph.adjust"},{"target","selection"},{"units","frame"},{"increment",5}};
    const auto detailControls=SpeedEditorProfileEdits::assign({},"cam_2","hold",detailed,{},"EditTimeline");
    bool wholeBinding=false;
    Runtime exact(profile(detailControls),[&](const QJsonObject &assignment) {
        wholeBinding=assignment==detailed;
        return Runtime::CommandCapability{false,"ColorNodegraph","unsupported-native-context"};
    });
    binding=exact.resolve("cam_2","hold",{"EditTimeline"});
    check(wholeBinding && binding.assignment==detailed && binding.commandId=="ColorNodegraph.adjust","capability sees exact command identity and all parameters");
    check(binding.assignmentContext=="EditTimeline" && binding.commandContext=="ColorNodegraph","mapping scope and command native context remain distinct");
    check(binding.kind==Kind::Command && !binding.commandSupported && binding.reason=="unsupported-native-context","unsupported explicit command never silently falls back to native");
    check(Runtime(profile(detailControls)).resolve("cam_2","hold",{"EditTimeline"}).reason=="command-capability-unavailable","missing adapter cannot make command eligible");
    check(!Runtime(QJsonObject{}).valid(),"missing committed profile rejected");
    auto forged=SpeedEditorProfile::native();forged["controls"]=detailControls;
    check(!Runtime(forged).valid(),"native identity cannot carry hidden custom bindings");
    check(native.resolve("invented-key","press").kind==Kind::Invalid,"unknown physical key rejected");
    check(native.resolve("cam_1","left").kind==Kind::Invalid,"gesture must match current role");
    check(native.resolve("cam_1","press",{"EditTimeline","EditTimeline"}).kind==Kind::Invalid,"duplicate context chain rejected");
    check(native.resolve("cam_1","press",{QString()}).kind==Kind::Invalid,"Application is implicit and cannot appear as empty context entry");
    check(native.resolve("cam_1","press",{}, {"unknown"}).kind==Kind::Invalid,"unknown held key rejected");
}
} // namespace OpenGateTest
