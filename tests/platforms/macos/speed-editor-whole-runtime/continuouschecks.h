// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
namespace {
struct ContinuousFixture {
    using Result=Unbound::SpeedEditorContinuousRuntime::Result;
    QStringList begins;QList<qint32> updates;int ends=0;bool active=false,incompleteEnd=false,failBegin=false;
    std::function<void()> onBegin;
    static QStringList operations() {return {"speed-editor.native.move","speed-editor.native.roll","speed-editor.native.audio-level",
        "speed-editor.native.trim-in","speed-editor.native.trim-out","speed-editor.native.slip-source",
        "speed-editor.native.slip-destination","speed-editor.native.transition-duration"};}
    Unbound::SpeedEditorContinuousRuntime::Port port() {
        return {
            [](const QString &id){return operations().contains(id);},
            [this](const QString &id){begins.append(id);active=true;if(onBegin)onBegin();return Result{!failBegin,true,failBegin?QString("native begin failed"):QString()};},
            [this](qint32 units,double){updates.append(units);return Result{true,active,{}};},
            [this]{++ends;if(!incompleteEnd)active=false;return Result{!active,active,active?QString("native end pending"):QString()};},{}
        };
    }
    static void assign(WholeFixture &f,const QString &key,const QString &id,bool mode=false,const QString &modifier={}) {
        const auto parts=mode?QStringList{"left","right"}:QStringList{"hold","hold_left","hold_right"};
        for(const auto &part:parts)f.assign(key,part,id,modifier);
    }
};
}
template<class Check> void checkWholeContinuousCommands(Check check) {
    using namespace Unbound;
    for(const auto &id:ContinuousFixture::operations()) {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Native held function");f.clear("cam_9");
        ContinuousFixture::assign(f,"cam_9",id);f.profiles->save();
        check(f.mappings.size()==1 && f.mappings.first().heldWheel,"native held function admits arbitrary physical key and owns its wheel");
        f.report(WholeFixture::buttons({59}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        check(operation.begins==QStringList{id},"native hold begins selected function exactly once");
        f.report(WholeFixture::wheel(-512));f.drain();f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.updates==QList<qint32>{-512,4096} && operation.begins.size()==1 && f.calls.isEmpty(),
            "continuous function receives unchanged relative input without one-shot command replay");
        f.report(WholeFixture::buttons({}));f.drain();
        check(operation.ends==1 && !operation.active && f.nativePresses.isEmpty(),"physical release ends native function without original button leakage");
        f.report(WholeFixture::buttons({59}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        operation.incompleteEnd=true;f.profiles->select(SpeedEditorProfile::nativeId());
        check(operation.active,"incomplete native release remains tracked after selecting Native profile");
        operation.incompleteEnd=false;f.drain();
        check(!operation.active && operation.ends>=3,"pending release retries even when no custom mapping is active");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Native function mode");f.clear("ripl_owr","mode");
        ContinuousFixture::assign(f,"ripl_owr","speed-editor.native.move",true);
        f.profiles->setBehavior("cut","modifier");ContinuousFixture::assign(f,"ripl_owr","speed-editor.native.audio-level",true,"cut");f.profiles->save();
        f.report(WholeFixture::buttons({3}));f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(0));f.drain();
        check(!operation.active && operation.begins.isEmpty(),"zero-motion mode reports do not create a native edit transaction or select targets");
        f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.active && operation.begins.last()=="speed-editor.native.move","latched mode begins native function on directional input after button release");
        f.report(WholeFixture::buttons({15}));f.drain();
        check(!operation.active && operation.ends==1,"modifier transition retires previous native transaction before another wheel event");
        f.report(WholeFixture::wheel(-4096));f.drain();
        check(operation.active && operation.begins.last()=="speed-editor.native.audio-level","modified mode starts its selected native function");
        f.report(WholeFixture::buttons({}));f.drain();f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.active && operation.begins.last()=="speed-editor.native.move","modifier release restores mode's normal function");
        f.report(WholeFixture::buttons({29}));f.report(WholeFixture::buttons({}));f.drain();
        check(!operation.active && operation.ends==3,"native JOG exits and finishes continuous mode without custom button events");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Native interruption");f.clear("cam_1");
        ContinuousFixture::assign(f,"cam_1","speed-editor.native.roll");f.profiles->save();
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        f.context={{"ColorNodes"},"other-owner",{}};f.drain();
        check(!operation.active && operation.ends==1,"page or panel context change ends held native function without input");
        f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        f.filter.retire(1);f.drain();
        check(!operation.active && operation.ends==2,"device disconnect ends held native function without release report");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Continuous lease transitions");f.clear("cam_1");
        ContinuousFixture::assign(f,"cam_1","speed-editor.native.roll");
        f.profiles->setBehavior("cut","modifier");f.profiles->save();
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        f.report(WholeFixture::buttons({51,15}));f.report(WholeFixture::buttons({51}));f.drain();
        check(!operation.active && operation.ends==1,"modifier round trip between polls retires the original native transaction");
        f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.active && operation.begins.size()==2,"new wheel motion can start a fresh transaction after modifier round trip");
        f.report(WholeFixture::buttons({51,9}));f.report(WholeFixture::buttons({51}));f.drain();
        check(!operation.active && operation.ends==2,"native held operation round trip between polls retires continuous custom edit");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Independent Hold function");f.clear("cam_1");
        f.profiles->edit(SpeedEditorProfileEdits::assign(f.profiles->current().value("controls").toObject(),
            "cam_1","hold",{{"command","speed-editor.native.roll"}},{},{}));f.profiles->save();
        check(f.mappings.size()==1,"continuous Hold assignment does not require matching dial assignments");
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        check(operation.active && operation.begins.size()==1,"independently assigned Hold begins its native transaction");
        f.report(WholeFixture::wheel(512));f.drain();
        check(!operation.active && operation.ends==1 && operation.updates.isEmpty(),
            "unassigned direction ends Hold transaction without inheriting its motion effect");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Failed native begin");f.clear("cam_1");
        ContinuousFixture::assign(f,"cam_1","speed-editor.native.roll");f.profiles->save();
        operation.failBegin=true;operation.incompleteEnd=true;
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        check(operation.active && operation.ends==1,"failed native begin immediately attempts release and retains unfinished cleanup");
        f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.updates.isEmpty() && operation.begins.size()==1 && operation.ends>1,
            "same-source wheel input cannot reuse a failed begin while release is pending");
        operation.failBegin=false;operation.incompleteEnd=false;f.drain();
        check(!operation.active,"failed-begin cleanup retries without further input");
        f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.begins.size()==2 && operation.updates==QList<qint32>{4096},
            "fresh motion starts a new native transaction only after failed-begin cleanup finishes");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Interrupted native release");f.clear("cam_1");
        ContinuousFixture::assign(f,"cam_1","speed-editor.native.roll");f.profiles->save();
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        operation.incompleteEnd=true;f.block="modal-dialog";f.drain();
        check(operation.active && operation.ends==1,"modal interruption retains native cleanup that has not finished");
        f.block.clear();f.report(WholeFixture::wheel(4096));f.drain();
        check(operation.updates.isEmpty() && operation.begins.size()==1,
            "unblocking does not resume an operation whose release is still pending");
        operation.incompleteEnd=false;f.drain();
        check(!operation.active,"pending interrupted release completes independently of new input");
    }
    {
        ContinuousFixture operation;WholeFixture f(true,operation.port());f.profiles->create("Reentrant native begin");f.clear("cam_1");
        ContinuousFixture::assign(f,"cam_1","speed-editor.native.roll");f.profiles->save();
        operation.onBegin=[&]{f.profiles->select(SpeedEditorProfile::nativeId());};
        f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
        check(operation.ends==1 && !operation.active && f.mappings.isEmpty(),"profile switch inside native begin defers release and retires operation before returning");
    }
}
