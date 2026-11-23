// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorcommandruntime.h"
#include <QTemporaryDir>
#include <cstdio>

#include "speed-editor-command-runtime/fixture.h"
#include "speed-editor-command-runtime/contextchecks.h"
#include "speed-editor-command-runtime/readinesschecks.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);int failures=0;
    const auto check=[&](bool pass,const char *message){if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    using namespace Unbound;
    checkContextRuntime(check);
    checkRuntimeReadiness(check);
    {
        Fixture f(true);
        check(f.profiles->create("Double-only Close Up").isEmpty() && f.configure("close_up").isEmpty(),"prepare Close Up profile");
        check(f.profiles->assign("close_up","press",{{"unassigned",true}}).isEmpty() &&
            f.profiles->assign("close_up","double_press",{{"command","savedMarkerAlias"}}).isEmpty() &&
            f.profiles->save().isEmpty(),"save double-only command with cleared single");
        check(f.mappings.size()==1 && f.mappings.first().pairedEdges && f.detectors.size()==1 && f.detectors.first()->doubles,
            "double-only assignment owns paired input and requests native double recognition");
        f.press(4);f.press(4,false);f.runtime->drain();
        check(f.nativeCalls==0 && f.markerCalls==0 && f.detectors.first()->edges==QList<bool>{true,false},
            "first tap reaches detector without firing custom or original native command");
        f.detectors.first()->deliver("press");f.runtime->drain();
        check(f.markerCalls==0,"cleared single remains cleared after native delayed-single emission");
        f.press(4);f.runtime->drain();f.detectors.first()->deliver("double_press");f.runtime->drain();
        check(f.markerCalls==1 && f.nativeCalls==0,"native double emission dispatches saved command exactly once without native fallback");
        auto stale=f.detectors.first();
        check(f.profiles->assign("close_up","double_press",{{"command","someOtherAction"}}).isEmpty() && f.profiles->save().isEmpty(),"replace double command without reopening");
        stale->deliver("double_press");f.runtime->drain();
        check(f.markerCalls==1 && f.otherCalls==0,"obsolete detector callback cannot dispatch after profile publication");
        f.press(4);f.runtime->drain();f.detectors.last()->deliver("double_press");f.runtime->drain();
        check(f.otherCalls==1,"replacement double command routes through new generation");
    }
    {
        Fixture f;
        check(f.profiles->create("Saved command flow").isEmpty() && f.configure("cam_7").isEmpty(),"prepare arbitrary physical key through real profile owner");
        const auto custom=f.profiles->activeId();
        check(f.mappings.isEmpty() && f.captured==0,"draft mapping never captures native catalog or publishes hardware ownership");
        f.press(7);f.runtime->drain();
        check(f.nativeCalls==1 && f.markerCalls==0,"unsaved draft leaves physical input native");
        check(f.profiles->save().isEmpty() && f.mappings.size()==1 && f.acquired==1,"Save activates admitted button mapping");
        f.press(7);f.runtime->drain();
        check(f.markerCalls==1 && f.otherCalls==0 && f.consumed==1 && f.executed==1 && f.nativeCalls==1,
            "physical request dispatches exact saved alias through native QAction once without native fallback");
        const auto original=f.mappings.first();
        check(f.profiles->assign("cam_7","press",{{"unassigned",true}}).isEmpty(),"clear assignment as draft");
        f.press(7);f.runtime->drain();
        check(f.markerCalls==2,"draft clear keeps committed command active");
        check(f.profiles->save().isEmpty() && f.mappings.isEmpty(),"saved clear removes physical ownership");
        check(f.configure("cam_7","someOtherAction").isEmpty() && f.profiles->save().isEmpty(),"reassign immediately without reopening editor");
        // Old request has the current physical epoch but an obsolete profile token.
        f.ready.append({original.token,original.logicalKey,1,f.epoch});f.runtime->drain();
        check(f.markerCalls==2 && f.otherCalls==0,"current-epoch request with stale profile token is ignored");
        f.press(7);f.runtime->drain();check(f.otherCalls==1,"replacement command executes on same physical button");
        f.other->setEnabled(false);const auto nativeBefore=f.nativeCalls,consumedBefore=f.consumed;
        f.press(7);f.runtime->drain();
        check(f.otherCalls==1 && f.nativeCalls==nativeBefore && f.consumed==consumedBefore+1,"disabled native QAction consumes custom input without falling back");
        f.runtime->refresh();check(f.mappings.size()==1,"disabled native action remains an admitted saved mapping");
        f.other->setEnabled(true);
        check(f.profiles->select(SpeedEditorProfile::nativeId()).isEmpty() && f.mappings.isEmpty(),"select Native profile immediately stops remapping");
        f.press(7);f.runtime->drain();check(f.nativeCalls==nativeBefore+1 && f.otherCalls==1,"Native profile delivers original physical action");
        check(f.profiles->select(custom).isEmpty() && f.mappings.size()==1,"select custom profile restores saved mapping");
        check(f.profiles->assign("cam_7","double_press",{{"command","savedMarkerAlias"}}).isEmpty() && f.profiles->save().isEmpty(),"persist unsupported custom double gesture");
        check(f.mappings.isEmpty() && f.runtime->describe("cam_7").contains("Double press") &&
            f.runtime->describe("cam_7").contains("not active"),"unsupported double gesture is reported and whole button stays native");
    }
    {
        Fixture f;check(f.profiles->create("Reentrant flow").isEmpty() && f.configure("roll").isEmpty() && f.profiles->save().isEmpty(),"independent physical key admits same command");
        const auto switchProfile=QObject::connect(f.marker,&QAction::triggered,[&]{f.profiles->select(SpeedEditorProfile::nativeId());});
        f.press(19);f.press(19);f.runtime->drain();
        check(f.markerCalls==1 && f.mappings.isEmpty(),"command-triggered profile change invalidates remaining old-batch requests");
        QObject::disconnect(switchProfile);
    }
    {
        Fixture f;f.acquireError="fixture-native-owner-unavailable";
        check(f.profiles->create("Failed acquisition").isEmpty() && f.configure("cam_7").isEmpty() && f.profiles->save().isEmpty(),"save eligible profile while input adapter cannot acquire");
        check(f.mappings.isEmpty() && f.runtime->describe("cam_7").contains("not active") &&
            f.runtime->describe("cam_7").contains(f.acquireError),"failed physical acquisition never reports active mapping");
        f.press(7);f.runtime->drain();check(f.nativeCalls==1 && f.markerCalls==0,"failed acquisition preserves native input");
    }
    {
        Fixture f;f.workspace=false;
        check(f.profiles->create("Readiness").isEmpty() && f.configure("cam_7").isEmpty() && f.profiles->save().isEmpty(),"save before workspace ready");
        check(f.captured==0 && f.runtime->needsRefresh() && f.mappings.isEmpty(),"workspace readiness prevents hidden catalog factory work");
        f.workspace=true;f.runtime->refresh();
        check(f.mappings.size()==1 && !f.runtime->needsRefresh(),"bounded readiness refresh admits saved profile");
        f.block="text-editing";f.press(7);f.runtime->drain();
        check(f.markerCalls==0 && f.consumed==1,"text-entry block consumes admitted request without invoking action");
        f.block.clear();f.press(7);f.inputFailure="fixture-provenance-failed";f.runtime->drain();
        check(f.markerCalls==0 && f.runtime->describe("cam_7").contains("paused"),
            "native provenance failure blocks queued dispatch and reports paused input");
    }
    std::printf("speed editor command runtime failures=%d\n",failures);return failures?1:0;
}
