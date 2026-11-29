// SPDX-License-Identifier: MIT
#pragma once
#include "continuouschecks.h"

template<class Check> void checkWholeContextBarrier(Check check) {
    using namespace Unbound;
    {
        WholeFixture f;f.profiles->create("Dispatch changes focus");
        for(const auto &key:{"cam_1","cam_2","cam_3"})f.clear(key);
        f.assign("cam_1","press","singleAction");f.assign("cam_2","press","zoomOut");
        f.assign("cam_3","press","zoomIn",{},"ColorNodes");f.profiles->save();
        QObject::connect(f.actions["singleAction"],&QAction::triggered,[&] {
            f.context={{"ColorNodes"},"color-owner",{}};
            f.report(WholeFixture::buttons({51,52,53}));
        });
        f.report(WholeFixture::buttons({51,52}));f.drain();f.drain();
        check(f.calls["singleAction"]==1 && !f.calls["zoomOut"] && !f.calls["zoomIn"],
            "dispatch-time focus mismatch fences raw input queued reentrantly as well as remaining commands");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({53}));f.drain();
        check(f.calls["zoomIn"]==1,"fresh press executes in new context after dispatch-time input barrier");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());
        f.profiles->create("Synchronous native cancellation");f.clear("cam_9");
        ContinuousFixture::assign(f,"cam_9","speed-editor.native.move");f.profiles->save();
        f.report(WholeFixture::buttons({59}));f.drain();const auto stale=f.detectors.last();
        stale->deliver("hold");f.drain();check(operation.active,"context barrier native transaction starts before focus change");
        f.changeContext({{"ColorNodes"},"color-owner",{}});
        check(!operation.active && operation.ends==1,"synchronous context boundary completes native transaction before another GUI drain");
        f.changeContext({{"EditTimeline"},"timeline-owner",{}});stale->deliver("hold");f.drain();
        check(operation.begins.size()==1 && !operation.active,"focus round trip cannot revive cancelled native hold callback");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({59}));f.drain();
        f.detectors.last()->deliver("hold");f.drain();
        check(operation.active && operation.begins.size()==2,"fresh held input begins a new native transaction after context barrier");
        f.report(WholeFixture::buttons({}));f.drain();
    }
    {
        WholeFixture f;f.profiles->create("Raw context boundary");f.clear("close_up");
        f.assign("close_up","press","zoomOut",{},"EditTimeline");
        f.assign("close_up","press","zoomIn",{},"ColorNodes");f.profiles->save();
        f.report(WholeFixture::buttons({4})); // Queued in the old native context.
        f.context={{"ColorNodes"},"color-owner",{}};f.drain();
        check(!f.calls["zoomOut"] && !f.calls["zoomIn"],"fallback context mismatch discards queued raw press instead of retargeting it");
        check(f.report(WholeFixture::buttons({4}))==WholeFixture::buttons({}),"old held press remains suppressed after fallback context cancellation");
        f.report(WholeFixture::buttons({}));f.drain();f.report(WholeFixture::buttons({4}));f.drain();
        check(f.calls["zoomIn"]==1 && !f.calls["zoomOut"] && f.nativePresses.isEmpty(),"fresh press after fallback boundary uses new context exactly once");
    }
    {
        WholeFixture f;f.profiles->create("Focus round trip");f.clear("cam_9");f.clear("close_up");
        f.assign("cam_9","double_press","doubleAction");f.assign("close_up","press","singleAction");f.profiles->save();
        for(int i=0;i<2;++i){f.report(WholeFixture::buttons({59}));f.report(WholeFixture::buttons({}));}
        f.drain();const auto stale=f.detectors.last();
        f.report(WholeFixture::buttons({4}));const auto oldEpoch=f.filter.epoch();
        f.changeContext({{"ColorNodes"},"color-owner",{}});
        f.changeContext({{"EditTimeline"},"timeline-owner",{}});
        stale->deliver("double_press");f.drain();
        check(f.filter.epoch()>oldEpoch && !f.calls["doubleAction"] && !f.calls["singleAction"],
            "focus round trip cancels both delayed recognizer and old queued raw press even when context returns to same identity");
        f.report(WholeFixture::buttons({}));f.drain();
        for(int i=0;i<2;++i){f.report(WholeFixture::buttons({59}));f.report(WholeFixture::buttons({}));}
        f.drain();f.detectors.last()->deliver("double_press");f.drain();
        f.report(WholeFixture::buttons({4}));f.drain();
        check(f.calls["doubleAction"]==1 && f.calls["singleAction"]==1 && f.nativePresses.isEmpty(),
            "fresh physical gestures execute after synchronous context barrier without profile or device restart");
    }
    {
        WholeFixture f;f.profiles->create("Mode context boundary");f.clear("ripl_owr","mode");
        f.assign("ripl_owr","right","zoomIn");f.assign("ripl_owr","right","nextMarker",{},"ColorNodes");f.profiles->save();
        f.report(WholeFixture::buttons({3}));f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(40960));f.drain();const auto before=f.calls["zoomIn"];
        check(before==16 && f.filter.activeCustomMode(1)==3,"persistent mode starts bounded directional delivery");
        f.changeContext({{"ColorNodes"},"color-owner",{}});f.drain();f.drain();
        check(f.calls["zoomIn"]==before && f.filter.activeCustomMode(1)==3,"context barrier drops old wheel backlog while preserving selected persistent mode");
        f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["nextMarker"]==5 && f.calls["zoomIn"]==before,"fresh wheel in retained mode uses new context mapping");
        f.changeContext({{"EditTimeline"},"timeline-owner",{}});f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["zoomIn"]==before+5 && f.calls["nextMarker"]==5,"returning context preserves mode latch and restores ordinary direction mapping");
        f.report(WholeFixture::buttons({29}));f.report(WholeFixture::buttons({}));f.drain();
        check(f.filter.activeCustomMode(1)==0 && f.report(WholeFixture::wheel(4096))==WholeFixture::wheel(4096),
            "Native JOG still exits custom latch after context transitions");
    }
    {
        WholeFixture f;f.profiles->create("Held modifier context boundary");f.clear("cam_9");
        f.assign("cam_9","press","singleAction");f.profiles->setBehavior("cut","modifier");
        f.assign("cam_9","press","nextMarker","cut");f.profiles->save();
        f.report(WholeFixture::buttons({59,15}));f.drain();
        f.changeContext({{"ColorNodes"},"color-owner",{}});
        f.report(WholeFixture::buttons({15}));f.report(WholeFixture::buttons({59,15}));f.drain();
        check(f.calls["nextMarker"]==1 && f.calls["singleAction"]==1,
            "modifier held across context boundary stays quarantined until release instead of affecting fresh target input");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({59,15}));f.drain();
        check(f.calls["nextMarker"]==2 && f.calls["singleAction"]==1,"fresh modifier episode after release resumes its saved alternate mapping");
    }
}
