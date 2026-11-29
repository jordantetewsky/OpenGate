// SPDX-License-Identifier: MIT
#pragma once
#include "nativevariantchecks.h"

// Resolver capabilities/effects and the observation itself are substituted. The
// production report filter captures the decision once per physical episode;
// translation, recognition and assignment dispatch use that exact snapshot.
template<class Check> void checkWholeNativeSource(Check check) {
    using namespace Unbound;
    using Originals=SpeedEditorOriginalCommands;
    SpeedEditorNativeSource decision{67,true,true};int reads=0,staticQueries=0,unknown=0,suppressed=0;
    QList<SpeedEditorNativeSource> queries;
    WholeFixture f(true,{},false,{},{},[&](const QString &key,const QString &gesture,const SpeedEditorNativeSource *source) {
        Originals::Outcome outcome;if(key!="roll")return outcome;
        if(!source)++staticQueries;
        else {
            queries.append(*source);
            if(!source->valid){++unknown;return outcome;}
            if(!source->entered) {
                ++suppressed;outcome.kind=Originals::Kind::NoAction;outcome.policy=SpeedEditorGesturePolicy{false,1,false};return outcome;
            }
            if(source->logicalKey!=11 && source->logicalKey!=67 && source->logicalKey!=68)return outcome;
        }
        outcome.policy=SpeedEditorGesturePolicy{true,!source || source->logicalKey!=11?7:1,true};
        if(gesture.contains("left") || gesture.contains("right"))outcome.kind=Originals::Kind::NoAction;
        else {
            outcome.kind=Originals::Kind::Command;
            const QString id=gesture=="press"?(source && source->logicalKey==68?"previousMarker":"singleAction"):gesture=="double_press"?"doubleAction":gesture=="double_hold"?"nextMarker":"holdAction";
            outcome.command={id,id,{}};
        }
        return outcome;
    });
    f.nativeSource=[&](std::uint16_t,SpeedEditorNativeSource::Observation observation){++reads;check(observation==SpeedEditorNativeSource::Observation::Down,"source query for actual owned press is not an initial held-device observation");return decision;};
    f.profiles->create("Native source is physical episode state");f.assign("roll","press","zoomIn");f.profiles->save();
    check(staticQueries>0 && f.mappings.size()==1,"admission queries static capabilities without fabricating a press snapshot");
    f.report(WholeFixture::buttons({11}));f.drain();
    check(reads==1 && f.detectors.last()->policy.flags==7 && !f.calls["zoomIn"],"nonphysical logical67 selects its supplied native flags7 policy while physical ROLL remains the mapping destination");
    decision={11,true,true};f.report(WholeFixture::wheel(4096));f.drain();f.report(WholeFixture::buttons({}));f.drain();
    check(reads==1 && !queries.isEmpty() && queries.last().logicalKey==67,"held wheel and release retain the captured logical identity after native gates change");
    const auto retired=f.detectors.last();f.report(WholeFixture::buttons({11}));f.drain();
    check(reads==2 && f.detectors.last()!=retired && f.detectors.last()->policy.flags==1,"fresh physical down captures remapped identity and selects flags1 independently of the static flags7 capability");
    retired->deliver("double_hold");f.drain();check(!f.calls["nextMarker"],"old-family second-hold callback cannot execute after a fresh remapped press");
    f.report(WholeFixture::buttons({}));f.drain();f.detectors.last()->deliver("press");f.drain();
    check(f.calls["zoomIn"]==1 && !f.calls["singleAction"],"changed native identity does not change the user's custom physical single assignment");
    decision={67,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({11}));f.drain();
    f.detectors.last()->deliver("double_hold");f.drain();
    check(f.calls["nextMarker"]==1 && !f.calls["holdAction"] && !f.calls["doubleAction"],"two matching native source snapshots deliver the remapped second-held variant rather than ordinary Hold");
    f.report(WholeFixture::buttons({}));f.drain();
    decision={67,true,false};f.report(WholeFixture::buttons({11}));f.drain();
    check(suppressed>0 && f.calls["zoomIn"]==2 && !f.calls["singleAction"],"verified native suppression yields Native no-action while the user's custom physical single still runs");
    f.report(WholeFixture::buttons({}));f.drain();
    decision={};f.report(WholeFixture::buttons({11}));f.drain();
    check(unknown>0 && f.calls["zoomIn"]==3 && !f.calls["singleAction"] && f.nativePresses.isEmpty(),"unknown native source remains unavailable rather than no-action, without suppressing a custom mapping or leaking raw native input");
    f.report(WholeFixture::buttons({}));f.drain();
    f.profiles->assign("roll","press",{{"native",true}});f.assign("roll","double_press","zoomOut");f.profiles->save();
    decision={11,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();const auto physical=f.detectors.last();
    decision={67,true,true};f.report(WholeFixture::buttons({11}));f.drain();
    check(f.detectors.last()==physical && physical->policy.flags==3 && !physical->policy.nativeFamily,"custom double keeps one physical recognizer across Native logical family changes");
    physical->deliver("double_press");physical->deliver("double_hold");f.drain();
    check(f.calls["zoomOut"]==1 && !f.calls["singleAction"] && f.calls["nextMarker"]==1,"custom double survives native remap and does not also execute original single or held-double");
    f.report(WholeFixture::buttons({}));f.drain();
    f.profiles->assign("roll","double_press",{{"disabled",true}});f.profiles->save();
    decision={67,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();const auto disabled=f.detectors.last();
    decision={67,true,false};f.report(WholeFixture::buttons({11}));f.drain();disabled->deliver("double_press");f.drain();
    check(f.detectors.last()==disabled && disabled->policy.flags==3 && !f.calls["singleAction"] && !f.calls["doubleAction"],"Disabled double stays suppressed when the second press becomes Native-suppressed");
    f.report(WholeFixture::buttons({}));f.drain();
    f.profiles->assign("roll","double_press",{{"native",true}});f.assign("roll","hold","zoomOut");f.profiles->save();
    decision={67,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();const auto family67=f.detectors.last();
    decision={68,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();const auto family68=f.detectors.last();
    check(family67!=family68 && family67->policy.flags==7 && family68->policy.flags==7,"different Native families keep separate pending recognizers even when both use flags7");
    queries.clear();family67->deliver("press");f.drain();
    check(f.calls["singleAction"]==1 && !queries.isEmpty() && queries.last().logicalKey==67,"earlier released Native family retains its pending single and original source after another family is tapped");
    queries.clear();family68->deliver("press");f.drain();
    check(f.calls["singleAction"]==1 && f.calls["previousMarker"]==1 && !queries.isEmpty() && queries.last().logicalKey==68,"later Native family independently delivers its own pending single");
    decision={67,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();
    decision={68,true,true};f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();
    f.changeContext({{"ColorNodes"},"changed-family-context",{}});family67->deliver("press");family68->deliver("press");f.drain();
    check(f.calls["singleAction"]==1 && f.calls["previousMarker"]==1,"context invalidation cancels every retained Native family recognizer together");
    SpeedEditorGestureRouter::Input input;input.nativeSource={67,true,true};
    const auto roundtrip=SpeedEditorInputTranslation::request(SpeedEditorInputTranslation::event(input),5.);
    check(roundtrip.nativeSource.valid && roundtrip.nativeSource.entered && roundtrip.nativeSource.logicalKey==67,"both shared translation directions preserve native source metadata exactly");
}

// More reconnects than the router's simultaneous-device bound must retire only
// the stale generation. Actual timer signals remain fixture-controlled.
template<class Check> void checkWholeRecognizerReconnect(Check check) {
    NativeVariantFixture s;auto &f=s.f;
    f.profiles->create("Retire stale device recognizers");f.assign("roll","hold","zoomIn");f.profiles->save();
    f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();
    const auto live=f.detectors.last();
    bool fresh=true,quiet=true;
    for(quint64 device=2;device<=14;++device) {
        f.filter.connect(device);f.report(WholeFixture::buttons({}),device);
        const auto before=f.detectors.last();
        f.report(WholeFixture::buttons({11}),device);f.report(WholeFixture::buttons({}),device);f.drain();
        const auto retired=f.detectors.last();fresh=fresh && retired!=before;
        f.filter.retire(device);f.drain();
        retired->deliver("press");retired->deliver("double_press");f.drain();
        quiet=quiet && !f.calls["singleAction"] && !f.calls["doubleAction"];
    }
    check(fresh,"more than eight sequential reconnect generations each create a fresh Native recognizer");
    check(quiet,"retired generations cannot deliver delayed Native singles or doubles after disconnect");
    live->deliver("press");f.drain();
    check(f.calls["singleAction"]==1,"retiring disconnected recognizers preserves another live device's pending Native result");
    f.filter.connect(15);f.report(WholeFixture::buttons({}),15);
    f.report(WholeFixture::buttons({11}),15);f.report(WholeFixture::buttons({}),15);f.drain();
    f.detectors.last()->deliver("press");f.drain();
    check(f.calls["singleAction"]==2,"fresh input still dispatches after repeated reconnect cleanup");
}

// A modifier release separates recognizers, not the validity of an earlier
// tap's captured assignment. No cross-layer double and no discarded first tap.
template<class Check> void checkWholeModifierRecognizerLayers(Check check) {
    NativeVariantFixture s;auto &f=s.f;
    f.profiles->create("Pending singles retain modifier layer");f.profiles->setBehavior("cut","modifier");
    f.assign("roll","press","zoomIn","cut");f.assign("roll","double_press","zoomOut","cut");f.profiles->save();
    f.report(WholeFixture::buttons({11,15}));f.report(WholeFixture::buttons({15}));f.drain();const auto alternate=f.detectors.last();
    f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();const auto ordinary=f.detectors.last();
    check(alternate!=ordinary && alternate->policy.flags==3 && ordinary->policy.flags==7,
        "modifier change starts a separate effective-layer recognizer with its own Native/custom policy");
    alternate->deliver("press");f.drain();ordinary->deliver("press");f.drain();
    check(f.calls["zoomIn"]==1 && f.calls["singleAction"]==1 && !f.calls["zoomOut"] && !f.calls["doubleAction"],
        "both pending singles execute their captured layers without dropping the first or making a cross-layer double");
    for(int tap=0;tap<2;++tap) {f.report(WholeFixture::buttons({11,15}));f.report(WholeFixture::buttons({15}));}
    f.drain();alternate->deliver("double_press");f.drain();
    check(f.calls["zoomOut"]==1 && !f.calls["doubleAction"] && f.calls["zoomIn"]==1,
        "two taps in the retained modifier layer still execute its custom double exactly once");
    f.report(WholeFixture::buttons({}));f.drain();
    f.report(WholeFixture::buttons({11,15}));f.report(WholeFixture::buttons({15}));f.drain();
    f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));f.drain();
    f.profiles->select(Unbound::SpeedEditorProfile::nativeId());alternate->deliver("press");ordinary->deliver("press");f.drain();
    check(f.calls["zoomIn"]==1 && f.calls["singleAction"]==1,"profile switching cancels every retained modifier layer together");
}
