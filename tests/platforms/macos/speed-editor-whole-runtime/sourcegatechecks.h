// SPDX-License-Identifier: MIT
#pragma once
#include "originalsplitchecks.h"

namespace {
struct SourcePreparationFixture {
    using Delivery=Unbound::SpeedEditorOriginalDelivery;
    QList<Delivery::SourceRequest> requests;
    QList<Delivery::Completion> completions;
    bool synchronous=false,reject=false;
    std::function<void()> duringPrepare;
    Delivery::Port port() {
        return [this](const auto &request,auto complete) {
            requests.append(request);completions.append(complete);
            if(synchronous)complete({true,{}});
            if(duringPrepare)duringPrepare();
            return Delivery::Result{!reject,reject?QString("source-rejected"):QString()};
        };
    }
    void complete(bool ok=true) {if(!completions.isEmpty())completions.last()({ok,ok?QString():QString("source-failed")});}
};
}

// Native source effects/completion are injected. The original action body uses
// the real SPLIT adapter fixture. No test makes production's unavailable source
// protocol executable; it proves ordered dispatch through the shared contract.
template<class Check> void checkWholeSourcePreparation(Check check) {
    using namespace Unbound;
    {
        WholeSplitFixture s(true,{});s.saveOne("double_press");
        check(s.f.mappings.isEmpty() && s.f.runtime->describe("split").contains("source synchronization"),
            "original effect capability cannot advertise executable Native siblings without its required source port");
    }
    {
        SourcePreparationFixture source;WholeSplitFixture s(true,source.port());
        check(s.saveOne("double_press","doubleAction"),"source-gated original profile saves");
        s.f.clear("cam_9");s.f.assign("cam_9","press","holdAction");s.f.profiles->save();
        s.down();s.up();s.deliverGesture("press",false);s.f.report(WholeFixture::buttons({59}));s.f.drain();
        check(source.requests.size()==1 && source.requests.first().eligible->load() && !s.native.effects && !s.f.calls["holdAction"],
            "accepted pending native source preparation blocks original effect and later ordinary command in input order");
        check(!source.requests.first().requiresHeld,"resolved original tap source preparation remains eligible after physical release");
        s.f.drain();check(source.requests.size()==1 && !s.native.effects,"polling pending preparation neither resubmits source effects nor executes original action");
        source.complete();s.f.drain();
        check(s.native.effects==1 && s.f.calls["holdAction"]==1 && s.events==QStringList{"native.single","holdAction"} && s.f.nativePresses.isEmpty(),
            "completed source preparation invokes actual original adapter before following ordinary command without raw native leakage");
        source.complete();s.f.drain();check(s.native.effects==1,"duplicate source completion cannot repeat original gesture");
    }
    for(const QString &boundary:{QString("profile"),QString("context"),QString("disconnect")}) {
        SourcePreparationFixture source;WholeSplitFixture s(true,source.port());s.saveOne("double_press");s.tap();
        const auto verify=[&](bool ok,const char *message){const auto label=(boundary+": "+message).toUtf8();check(ok,label.constData());};
        verify(source.requests.size()==1 && !s.native.effects,"original action waits for native source boundary");
        if(boundary=="profile")s.f.profiles->select(SpeedEditorProfile::nativeId());
        else if(boundary=="context")s.f.changeContext({{"ColorNodes"},"color-owner",{}});
        else {s.f.filter.retire(1);s.f.drain();}
        verify(!source.requests.first().eligible->load(),"boundary invalidates native source eligibility before completion");
        source.complete();s.f.drain();verify(!s.native.effects && s.f.nativePresses.isEmpty(),"stale source completion cannot dispatch original effect after boundary");
    }
    for(bool rejected:{false,true}) {
        SourcePreparationFixture source;source.reject=rejected;WholeSplitFixture s(true,source.port());
        s.saveOne("double_press");s.tap();if(!rejected)source.complete(false);s.f.drain();
        check(!s.native.effects && s.f.nativePresses.isEmpty() && s.f.runtime->describe("split").contains(rejected?"source-rejected":"source-failed"),
            "rejected or failed source preparation exposes failure and never dispatches original effect or raw fallback");
        source.complete();s.f.drain();check(!s.native.effects,"late success cannot revive failed source preparation");
    }
    for(bool changesContext:{false,true}) {
        SourcePreparationFixture source;source.synchronous=true;WholeSplitFixture s(true,source.port());
        s.saveOne("double_press");
        if(changesContext)source.duringPrepare=[&]{s.f.context={{"ColorNodes"},"new-owner",{}};};
        s.tap();check(!s.native.effects,"even synchronous native completion defers original action through fresh context and input gates");
        s.f.drain();
        check(changesContext?(!s.native.effects && !source.requests.first().eligible->load()):s.native.effects==1,
            changesContext?"context changed reentrantly by source preparation cancels original effect":
                "unchanged context dispatches original once after synchronous preparation revalidation");
    }
    {
        SourcePreparationFixture source;WholeSplitFixture s(true,source.port());s.saveOne("double_press");
        s.f.clear("cam_9");s.f.assign("cam_9","press","singleAction");s.f.profiles->save();
        s.hold();
        check(source.requests.size()==1 && source.requests.first().requiresHeld && !s.f.calls["singleAction"],
            "pending original Hold source requires live physical ownership and preserves later ordinary queue order");
        s.f.report(WholeFixture::buttons({}));s.f.report(WholeFixture::buttons({59}));s.f.drain();
        check(!source.requests.first().eligible->load() && source.requests.size()==1 && s.operation.begins.isEmpty() && s.f.calls["singleAction"]==1,
            "release cancels pending native Hold preparation without resubmission and lets following ordinary command resume");
        source.complete();s.f.drain();check(s.operation.begins.isEmpty() && s.f.calls["singleAction"]==1,
            "late native Hold source completion after release cannot begin transaction or repeat following command");
    }
    {
        SourcePreparationFixture source;WholeSplitFixture s(true,source.port());s.saveOne("double_press");
        s.hold();s.wheel(4096);check(source.requests.size()==1 && !s.operation.active,"hold and queued wheel wait on one original source preparation");
        source.complete();s.f.drain();
        check(source.requests.size()==1 && s.operation.begins.size()==1 && s.operation.updates==QList<qint32>{4096},
            "original Hold and wheel share completed episode preparation without repeating native source effects");
        s.wheel(-4096);check(source.requests.size()==1 && s.operation.updates==QList<qint32>{4096,-4096},
            "subsequent same-episode direction preserves prepared source identity");s.up();
    }
    {
        SourcePreparationFixture source;WholeSplitFixture s(true,source.port());s.saveOne("double_press");
        s.f.clear("cam_9","mode");ContinuousFixture::assign(s.f,"cam_9","speed-editor.native.roll",true);s.f.profiles->save();
        s.f.report(WholeFixture::buttons({59}));s.f.report(WholeFixture::buttons({}));s.f.drain();s.wheel(-4096);
        s.operation.incompleteEnd=true;s.hold();
        check(s.operation.active && source.requests.isEmpty(),"unfinished prior native transaction prevents source preparation that can change transport state");
        s.operation.incompleteEnd=false;s.f.drain();
        check(!s.operation.active && source.requests.size()==1,"source preparation begins only after exact prior transaction cleanup completes");
        source.complete();s.f.drain();check(s.operation.active && s.operation.begins==QStringList{"speed-editor.native.roll","speed-editor.native.move"},
            "prepared original Hold starts its transaction after predecessor cleanup and source completion");s.up();
    }
}
