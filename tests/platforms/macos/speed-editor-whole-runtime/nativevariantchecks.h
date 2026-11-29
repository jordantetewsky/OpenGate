// SPDX-License-Identifier: MIT
#pragma once
#include "continuouschecks.h"
#include "../../../../src/platforms/macos/speededitornativegestures.h"

namespace {
// Capability/effect substitution exercises the native variant contract. The
// alternate uses a distinguishable existing fixture operation; it does not claim
// that Roll's native kind14 is implemented by that operation.
struct NativeVariantFixture {
    ContinuousFixture operation;
    bool alternateAvailable=true;
    WholeFixture f;
    NativeVariantFixture():f(true,operation.port(),false,{},{},[this](const auto &key,const auto &gesture,const Unbound::SpeedEditorNativeSource *) {
        using Originals=Unbound::SpeedEditorOriginalCommands;
        if(key!="roll")return Originals::Outcome{};
        Originals::Outcome result;result.policy=Unbound::SpeedEditorGesturePolicy{true,7,true};
        if(gesture.startsWith("double_hold") && !alternateAvailable)return Originals::Outcome{};
        result.kind=Originals::Kind::Command;
        const auto id=gesture=="press"?QString("singleAction"):gesture=="double_press"?QString("doubleAction"):
            gesture.startsWith("double_hold")?QString("speed-editor.native.move"):QString("speed-editor.native.roll");
        result.command={id,id,{}};result.doublePress=true;result.wheelRequiresHold=gesture.contains("left") || gesture.contains("right");return result;
    }) {}
    void down(){f.report(WholeFixture::buttons({11}));f.drain();}
    void up(){f.report(WholeFixture::buttons({}));f.drain();}
    void deliver(const QString &gesture){f.detector()->deliver(gesture);f.drain();}
    void wheel(int units){f.report(WholeFixture::wheel(units));f.drain();}
};
}

template<class Check> void checkWholeNativeVariants(Check check) {
    using namespace Unbound;
    {
        NativeVariantFixture s;s.f.profiles->create("Native second held variant");s.f.assign("roll","press","zoomIn");s.f.profiles->save();
        check(s.f.mappings.size()==1,"verified fixture variants admit one custom press with Native siblings");
        s.down();s.up();s.down();
        check(s.f.detectors.last()->policy.flags==7 && s.f.detectors.last()->policy.deferSingle,"Native double retains flags7 while custom single is deferred");
        s.deliver("double_hold");
        check(s.operation.begins==QStringList{"speed-editor.native.move"} && s.f.calls.isEmpty(),"second held result selects distinct original lifecycle without ordinary Hold or either tap");
        s.wheel(-4096);s.wheel(4096);
        check(s.operation.begins.size()==1 && s.operation.updates==QList<qint32>{-4096,4096},"Native wheel after second held result retains that variant in both directions");
        s.up();check(!s.operation.active && s.operation.ends==1,"second held lifecycle finishes on actual second release");
        s.down();s.deliver("hold");check(s.operation.begins.last()=="speed-editor.native.roll","fresh first held result restores ordinary Native Hold lifecycle");s.up();
        s.down();s.up();s.down();s.up();s.deliver("double_press");
        check(s.f.calls["doubleAction"]==1 && !s.f.calls["zoomIn"] && s.f.nativePresses.isEmpty(),"ordinary Native double stays independent of Native second hold and custom single");
        s.down();s.up();s.down();const auto stale=s.f.detectors.last();s.f.changeContext({{"ColorNodes"},"new-focus",{}});
        stale->deliver("double_hold");s.f.drain();check(!s.operation.active && s.operation.begins.size()==2,"focus invalidation rejects delayed second held result");
    }
    {
        NativeVariantFixture s;s.f.profiles->create("Custom double replaces native variants");s.f.assign("roll","double_press","zoomIn");s.f.profiles->save();
        s.down();s.up();s.down();check(s.f.detectors.last()->policy.flags==3,"custom double selects native flags3 instead of flags7");
        s.deliver("double_press");s.deliver("double_hold");
        check(s.f.calls["zoomIn"]==1 && !s.f.calls["singleAction"] && !s.f.calls["doubleAction"] && !s.operation.active,"custom double runs once and cannot also start hidden original second hold");s.up();
        s.f.profiles->assign("roll","double_press",{{"disabled",true}});s.f.profiles->save();s.down();s.up();s.down();s.deliver("double_press");s.deliver("double_hold");
        check(s.f.detectors.last()->policy.flags==3 && s.f.calls["zoomIn"]==1 && !s.operation.active,"Disabled double suppresses ordinary and held native double variants");
    }
    {
        NativeVariantFixture s;s.f.profiles->create("Custom Hold Native second hold");s.f.assign("roll","hold","holdAction");s.f.profiles->save();
        s.down();s.deliver("hold");check(s.f.calls["holdAction"]==1 && !s.operation.active,"custom ordinary Hold replaces only first held action");s.up();
        s.down();s.up();s.down();s.deliver("double_hold");
        check(s.f.calls["holdAction"]==1 && s.operation.begins==QStringList{"speed-editor.native.move"},"Native second held variant is never mapped through custom ordinary Hold");s.up();
    }
    {
        NativeVariantFixture s;s.f.profiles->create("One direction after native second hold");s.f.assign("roll","hold_left","zoomOut");s.f.profiles->save();
        s.down();s.up();s.down();s.deliver("double_hold");s.wheel(-4096);
        check(!s.operation.active && s.operation.ends==1 && s.f.calls["zoomOut"]==5,"custom direction retires the second held native transaction before custom commands");
        s.wheel(4096);check(s.operation.active && s.operation.begins==QStringList{"speed-editor.native.move","speed-editor.native.move"},"untouched opposite direction restarts the original second held variant");s.up();
    }
    {
        NativeVariantFixture s;s.alternateAvailable=false;s.f.profiles->create("Unavailable original alternate");s.f.assign("roll","press","zoomIn");s.f.profiles->save();
        check(s.f.mappings.isEmpty() && s.f.runtime->describe("roll").contains("held variant"),"flags7 Native double cannot be admitted without its reachable second held lifecycle");
    }
    {
        WholeFixture f;f.profiles->create("Disabled Hold scoped independently");f.clear("cam_9");f.assign("cam_9","press","singleAction");
        f.profiles->assign("cam_9","hold",{{"disabled",true}},{},"EditTimeline");f.profiles->save();
        f.report(WholeFixture::buttons({59}));f.drain();check(!f.calls["singleAction"] && !f.detectors.isEmpty(),"Disabled Hold defers custom single while a physical hold is unresolved");
        f.detectors.last()->deliver("hold");f.report(WholeFixture::buttons({}));f.drain();check(!f.calls["singleAction"],"Disabled Hold executes neither original Hold nor custom single");
        f.changeContext({{"ColorNodes"},"color",{}});f.report(WholeFixture::buttons({59}));f.drain();
        check(f.calls["singleAction"]==1,"scoped Disabled Hold does not impose recognition delay in another context");
    }
    {
        WholeFixture f;f.profiles->create("Context only on hidden variant");f.profiles->save();
        SpeedEditorRuntimeCommands commands(f.profiles->committedProfile(),{},{},[](const auto &key,const auto &gesture,const Unbound::SpeedEditorNativeSource *) {
            SpeedEditorOriginalCommands::Outcome result;if(key!="roll")return result;
            result.kind=SpeedEditorOriginalCommands::Kind::NoAction;result.policy=SpeedEditorGesturePolicy{true,7};
            if(gesture=="double_hold") {result.kind=SpeedEditorOriginalCommands::Kind::Command;result.command={"native.hidden","native.hidden",{}};}
            return result;
        });
        check(commands.requiresContext("roll") && commands.resolve("roll","double_hold",{{},{},"unavailable"}).id.isEmpty(),
            "an effectful hidden variant requires valid native context even when five visible Native rows are no-actions");
    }
    {
        const SpeedEditorGesturePolicy f7{true,7},f3{true,3},f1{true,1},immediate{true,1,false};
        check(SpeedEditorNativeGestures::signalGesture(1,4,true,f7)=="double_hold","actual bridge translates native DoublePressed result4 into distinct second hold");
        check(SpeedEditorNativeGestures::signalGesture(1,4,true,f3).isEmpty() && SpeedEditorNativeGestures::signalGesture(1,4,false,f7).isEmpty(),"bridge rejects impossible second held results for flags3 or a released key");
        check(SpeedEditorNativeGestures::signalGesture(0,3,true,f7)=="hold" && SpeedEditorNativeGestures::signalGesture(0,3,false,f7).isEmpty(),"bridge ordinary hold uses native SinglePressed result3 only while down");
        check(SpeedEditorNativeGestures::signalGesture(0,1,false,f1)=="press" && SpeedEditorNativeGestures::signalGesture(0,1,true,f1).isEmpty(),"deferred gate uses released SinglePressed result1");
        check(SpeedEditorNativeGestures::signalGesture(0,1,true,immediate)=="press","immediate native gate preserves down-edge single emission");
    }
}
