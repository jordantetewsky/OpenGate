// SPDX-License-Identifier: MIT
// Assembles production report filtering, committed profiles, gesture routing,
// contextual binding resolution and QAction dispatch. Native timer emissions and
// catalog discovery are substituted; this is not live Resolve/hardware acceptance.
#include "speed-editor-whole-runtime/fixture.h"
#include "speed-editor-whole-runtime/repeatchecks.h"
#include "speed-editor-whole-runtime/dormantchecks.h"
#include "speed-editor-whole-runtime/wheellifetimechecks.h"
#include "speed-editor-whole-runtime/inventorychecks.h"
#include "speed-editor-whole-runtime/continuouschecks.h"
#include "speed-editor-whole-runtime/escnativewheelchecks.h"
#include "speed-editor-whole-runtime/pointerchecks.h"
#include "speed-editor-whole-runtime/originalsplitchecks.h"
#include "speed-editor-whole-runtime/contextchecks.h"
#include "speed-editor-whole-runtime/gesturepolicychecks.h"
#include "speed-editor-whole-runtime/nativevariantchecks.h"
#include "speed-editor-whole-runtime/nativesourcechecks.h"
#include "speed-editor-whole-runtime/originalfullviewchecks.h"
#include "speed-editor-whole-runtime/originaldirectchecks.h"
#include "speed-editor-whole-runtime/sourcegatechecks.h"
#include "speed-editor-whole-runtime/directionoperationchecks.h"
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);int failures=0,checks=0;
    const auto check=[&](bool pass,const char *message){++checks;if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    using namespace Unbound;
    checkWholeDormantBindings(check);
    checkWholeHoldRepeat(check);
    checkWholeWheelLifetime(check);
    checkWholePhysicalInventory(check);
    checkWholeContinuousCommands(check);
    checkWholeEscNativeWheel(check);
    checkWholePointerCommand(check);
    checkWholeOriginalSplit(check);
    checkWholeContextBarrier(check);
    checkWholeGesturePolicy(check);
    checkWholeNativeVariants(check);
    checkWholeNativeSource(check);
    checkWholeRecognizerReconnect(check);
    checkWholeModifierRecognizerLayers(check);
    checkWholeOriginalFullView(check);
    checkWholeOriginalDirectArbitration(check);
    checkWholeSourcePreparation(check);
    checkIndependentContinuousDirections(check);
    {
        WholeFixture f;f.profiles->create("Any physical key");
        check(f.clear("cam_9").isEmpty(),"clear all gestures on user-selected CAM 9");f.assign("cam_9","press","singleAction");
        check(f.profiles->save().isEmpty() && f.published && f.mappings.size()==1,"saved arbitrary key publishes real raw report ownership");
        const auto filtered=f.report(WholeFixture::buttons({59}));f.drain();
        check(filtered==WholeFixture::buttons({}) && f.calls["singleAction"]==1 && f.nativePresses.isEmpty(),
            "physical CAM 9 report reaches chosen native QAction exactly once while original report key is removed");
        f.report(WholeFixture::buttons({}));f.drain();
        const auto native=WholeFixture::buttons({7,8,11});
        check(f.report(native)==native && f.nativePresses.size()==3 && f.nativePresses.contains(7) && f.nativePresses.contains(8) && f.nativePresses.contains(11),
            "unowned IN OUT ROLL chord remains byte-for-byte native while another key is mapped");
    }
    {
        WholeFixture f;f.profiles->create("Double-only Close Up");f.clear("close_up");f.assign("close_up","double_press","doubleAction");
        check(f.profiles->save().isEmpty() && f.detectors.size()==1 && f.detectors.first()->doubles,"double-only Close Up uses native timing detector port");
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));f.drain();
        check(f.calls["doubleAction"]==0 && !f.nativePresses.contains(4) && f.detectors.first()->edges==QList<bool>{true,false},
            "first Close Up tap is hidden from native insertion and reaches recognizer only");
        f.detectors.first()->deliver("press");f.drain();check(f.calls["doubleAction"]==0,"native single emission respects cleared single assignment");
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));f.drain();
        f.detectors.first()->deliver("double_press");f.drain();
        check(f.calls["doubleAction"]==1 && !f.nativePresses.contains(4),"double emission triggers mapped command once without native Close Up clip insertion");
    }
    {
        WholeFixture f;f.profiles->create("Modifier same report");f.clear("cam_1");f.assign("cam_1","press","singleAction");
        f.profiles->setBehavior("cut","modifier");f.assign("cam_1","press","zoomIn","cut");
        check(f.profiles->save().isEmpty() && f.mappings.size()==2,"saved CUT modifier and custom action are admitted together");
        check(f.report(WholeFixture::buttons({51,15}))==WholeFixture::buttons({}),"action-first report hides both custom key and modifier");f.drain();
        check(f.calls["zoomIn"]==1 && f.calls["singleAction"]==0,"same physical report resolves CUT held before action regardless of slot order");
        f.report(WholeFixture::buttons({}));f.drain();f.report(WholeFixture::buttons({51}));f.drain();
        check(f.calls["singleAction"]==1 && f.nativePresses.isEmpty(),"release modifier restores normal custom command without leaking either native key");
    }
    {
        WholeFixture f;f.profiles->create("Modified delayed double");f.clear("close_up");
        f.assign("close_up","double_press","doubleAction");f.profiles->setBehavior("cut","modifier");
        f.assign("close_up","double_press","nextMarker","cut");
        check(f.profiles->save().isEmpty(),"save alternate double gesture under CUT modifier");
        f.report(WholeFixture::buttons({4,15}));f.report(WholeFixture::buttons({15}));
        f.report(WholeFixture::buttons({4,15}));f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));f.drain();
        f.detectors.last()->deliver("double_press");f.drain();
        check(f.calls["nextMarker"]==1 && f.calls["doubleAction"]==0 && f.nativePresses.isEmpty(),
            "delayed double keeps modifier held at physical press even when modifier releases first");
    }
    {
        WholeFixture f;f.profiles->create("Mode directions");f.clear("ripl_owr","mode");
        f.assign("ripl_owr","left","zoomOut");f.assign("ripl_owr","right","zoomIn");
        f.profiles->setBehavior("cut","modifier");f.assign("ripl_owr","left","previousMarker","cut");f.assign("ripl_owr","right","nextMarker","cut");
        check(f.profiles->save().isEmpty(),"save arbitrary mode key and modifier directions");
        f.report(WholeFixture::buttons({3}));f.report(WholeFixture::buttons({}));f.drain();
        check(f.report(WholeFixture::wheel(-4096)).isEmpty(),"active custom mode consumes native wheel record");f.drain();
        f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["zoomOut"]==5 && f.calls["zoomIn"]==5,"relative dial left/right use copied native Jog scale of five");
        f.report(WholeFixture::buttons({15}));f.report(WholeFixture::wheel(-4096));f.drain();
        f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["previousMarker"]==5 && f.calls["nextMarker"]==5,"held CUT modifies both directions of already selected dial mode");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({11}));f.drain();
        const auto heldNativeWheel=WholeFixture::wheel(4096);
        check(f.report(heldNativeWheel)==heldNativeWheel && f.nativePresses.contains(11),"native ROLL held operation receives unchanged wheel even while custom mode is latched");f.drain();
        check(f.calls["zoomIn"]==5,"native held-wheel operation does not also trigger custom mode");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["zoomIn"]==10,"releasing native held operation restores latched custom wheel mode");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({30}));f.report(WholeFixture::buttons({}));f.drain();
        const auto wheel=WholeFixture::wheel(4096);
        check(f.report(wheel)==wheel && f.nativePresses.contains(30),"native SCROLL press leaves custom mode and restores original wheel report");f.drain();
        check(f.calls["zoomIn"]==10 && f.calls["nextMarker"]==5,"native mode exit does not dispatch another custom directional action");
    }
    {
        WholeFixture f;f.profiles->create("Held direction");f.clear("trans_dur");
        f.assign("trans_dur","hold_left","zoomOut");f.assign("trans_dur","hold_right","zoomIn");
        check(f.profiles->save().isEmpty() && f.mappings.first().heldWheel,"saved hold plus dial owns wheel only while the physical key is held");
        f.report(WholeFixture::buttons({14}));f.drain();f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["zoomIn"]==5 && !f.nativePresses.contains(14),"TRANS DUR hold plus wheel fires custom directional action without original held effect");
        f.report(WholeFixture::buttons({}));f.drain();const auto wheel=WholeFixture::wheel(4096);
        check(f.report(wheel)==wheel,"release held key returns wheel to native ownership");
    }
    {
        WholeFixture f;f.profiles->create("Bounded wheel");f.clear("ripl_owr","mode");f.assign("ripl_owr","left","zoomOut");f.assign("ripl_owr","right","zoomIn");f.profiles->save();
        f.report(WholeFixture::buttons({3}));f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(40960));f.drain();check(f.calls["zoomIn"]==16,"50-step wheel report dispatches at most sixteen commands in first GUI turn");
        f.drain();check(f.calls["zoomIn"]==32,"second GUI turn delivers next sixteen without another device report");
        f.drain();f.drain();check(f.calls["zoomIn"]==50,"bounded backlog eventually delivers all accepted relative steps");
        f.report(WholeFixture::wheel(512));f.drain();check(f.calls["zoomIn"]==50,"sub-step native-scaled motion does not round up");
        f.report(WholeFixture::wheel(512));f.drain();check(f.calls["zoomIn"]==51,"fractional relative motion accumulates across reports");
        f.report(WholeFixture::wheel(40960));f.drain();const auto before=f.calls["zoomIn"];
        f.profiles->select(SpeedEditorProfile::nativeId());f.drain();
        check(f.calls["zoomIn"]==before && f.mappings.isEmpty(),"switching profile cancels queued directional commands");
    }
    {
        WholeFixture f;f.profiles->create("Cleared ownership");f.clear("cam_8");
        check(f.profiles->save().isEmpty() && f.mappings.size()==1,"fully cleared button remains mapped for explicit suppression");
        check(f.report(WholeFixture::buttons({58}))==WholeFixture::buttons({}),"fully cleared physical key is removed from native report");f.drain();
        check(f.report(WholeFixture::wheel(4096)).isEmpty(),"cleared held-wheel directions suppress original native dial action");f.drain();
        check(f.nativePresses.isEmpty() && f.calls.isEmpty(),"cleared gestures dispatch no native or custom command");
        f.report(WholeFixture::buttons({}));f.drain();
        f.assign("cam_8","press","singleAction");f.profiles->save();f.report(WholeFixture::buttons({58}));
        f.profiles->select(SpeedEditorProfile::nativeId());f.drain();
        check(f.calls["singleAction"]==0,"profile publication discards old queued physical requests before command dispatch");
        check(f.report(WholeFixture::buttons({58}))==WholeFixture::buttons({}),"already owned physical press does not become native halfway through profile change");
        f.report(WholeFixture::buttons({}));check(f.report(WholeFixture::buttons({58}))==WholeFixture::buttons({58}),"after release a fresh key press follows selected Native profile");
    }
    {
        WholeFixture f;f.profiles->create("Context pending double");f.clear("close_up");
        f.assign("close_up","double_press","zoomOut",{},"EditTimeline");f.assign("close_up","double_press","zoomIn",{},"ColorNodes");
        check(f.profiles->save().isEmpty(),"save different context double assignments through real profile owner");
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));f.drain();auto stale=f.detectors.last();
        f.context={{"ColorNodes"},"color-owner",{}};stale->deliver("double_press");f.drain();
        check(f.calls["zoomOut"]==0 && f.calls["zoomIn"]==0,"native focus change cancels delayed double from old scoped mapping");
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));
        f.report(WholeFixture::buttons({4}));f.report(WholeFixture::buttons({}));f.drain();f.detectors.last()->deliver("double_press");f.drain();
        check(f.calls["zoomIn"]==1 && f.nativePresses.isEmpty(),"fresh physical double in new context dispatches its own mapping without native insertion");
    }
    std::printf("speed editor whole runtime: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
