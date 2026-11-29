// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"

template<class Check> void checkWholePhysicalInventory(Check check) {
    using namespace Unbound;
    for(const auto &physical:SpeedEditorPhysicalKeys::inventory) {
        const QString key=QString::fromLatin1(physical.key);
        const auto verify=[&](bool pass,const char *behavior) {
            const auto message=(key+": "+QString::fromLatin1(behavior)).toUtf8();check(pass,message.constData());
        };
        WholeFixture f;f.profiles->create("Every physical key");f.clear(key);
        f.assign(key,"press","singleAction");f.assign(key,"double_press","doubleAction");
        f.assign(key,"hold","holdAction");f.assign(key,"hold_left","zoomOut");f.assign(key,"hold_right","zoomIn");
        verify(f.profiles->save().isEmpty() && f.mappings.size()==1,"saved profile owns chosen physical key");
        const auto profile=f.profiles->activeId();
        f.report(WholeFixture::buttons({physical.rawKey}));f.drain();
        auto detector=f.detectors.last();
        f.report(WholeFixture::buttons({}));f.drain();detector->deliver("press");f.drain();
        verify(f.calls["singleAction"]==1,"single dispatches selected command");
        for(int i=0;i<2;++i) {f.report(WholeFixture::buttons({physical.rawKey}));f.report(WholeFixture::buttons({}));}
        f.drain();detector->deliver("double_press");f.drain();
        verify(f.calls["doubleAction"]==1 && f.calls["singleAction"]==1,"double dispatches without leaking single");
        f.report(WholeFixture::buttons({physical.rawKey}));f.drain();detector->deliver("hold");f.drain();
        f.report(WholeFixture::wheel(-4096));f.drain();f.report(WholeFixture::wheel(4096));f.drain();
        verify(f.calls["holdAction"]==1 && f.calls["zoomOut"]==5 && f.calls["zoomIn"]==5,
            "hold and both wheel directions use selected commands");
        f.report(WholeFixture::buttons({}));f.drain();
        verify(f.nativePresses.isEmpty(),"no original native action accompanies custom gestures");
        f.profiles->select(SpeedEditorProfile::nativeId());
        verify(f.report(WholeFixture::buttons({physical.rawKey}))==WholeFixture::buttons({physical.rawKey}),
            "switching to Native restores original input");
        f.report(WholeFixture::buttons({}));f.profiles->select(profile);
        f.report(WholeFixture::buttons({physical.rawKey}));f.drain();detector=f.detectors.last();
        f.report(WholeFixture::buttons({}));f.drain();detector->deliver("press");f.drain();
        verify(f.calls["singleAction"]==2,"switching back restores saved assignment without rebuilding device");
        const auto modifier=key=="cut"?QString("esc"):QString("cut");
        const quint16 modifierRaw=key=="cut"?49:15;
        f.profiles->setBehavior(modifier,"modifier");f.assign(key,"press","nextMarker",modifier);f.profiles->save();
        f.report(WholeFixture::buttons({physical.rawKey,modifierRaw}));f.drain();detector=f.detectors.last();
        f.report(WholeFixture::buttons({}));f.drain();detector->deliver("press");f.drain();
        verify(f.calls["nextMarker"]==1,"modifier selects alternate command on this physical key");
        f.assign(key,"press","previousMarker",{},"ColorNodes");f.profiles->save();
        f.changeContext({{"ColorNodes"},"color-owner",{}});
        f.report(WholeFixture::buttons({physical.rawKey}));f.drain();detector=f.detectors.last();
        f.report(WholeFixture::buttons({}));f.drain();detector->deliver("press");f.drain();
        verify(f.calls["previousMarker"]==1,"selected native panel context resolves this key's own assignment");
        f.clear(key,"mode");f.assign(key,"left","zoomOut");f.assign(key,"right","zoomIn");
        f.assign(key,"left","previousMarker",modifier);f.assign(key,"right","nextMarker",modifier);f.profiles->save();
        const auto leftBefore=f.calls["zoomOut"],rightBefore=f.calls["zoomIn"];
        f.report(WholeFixture::buttons({physical.rawKey}));f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(-4096));f.drain();f.report(WholeFixture::wheel(4096));f.drain();
        verify(f.calls["zoomOut"]==leftBefore+5 && f.calls["zoomIn"]==rightBefore+5,
            "chosen physical key becomes a persistent directional wheel mode");
        const auto previousBefore=f.calls["previousMarker"],nextBefore=f.calls["nextMarker"];
        f.report(WholeFixture::buttons({modifierRaw}));f.report(WholeFixture::wheel(-4096));f.drain();
        f.report(WholeFixture::wheel(4096));f.drain();
        verify(f.calls["previousMarker"]==previousBefore+5 && f.calls["nextMarker"]==nextBefore+5,
            "modifier changes both directions of this latched mode");
        f.report(WholeFixture::buttons({}));f.drain();
        const quint16 exit=physical.rawKey==29?30:29;
        f.report(WholeFixture::buttons({exit}));f.report(WholeFixture::buttons({}));f.drain();
        verify(f.report(WholeFixture::wheel(4096))==WholeFixture::wheel(4096),
            "native wheel mode exits this custom latch without profile or device restart");
    }
    // Isolate physical modifier eligibility from original-gesture execution:
    // the target is fully assigned, while every physical source starts Native.
    // The separate mixed-native contract covers untouched target siblings.
    for(const auto &physical:SpeedEditorPhysicalKeys::inventory) {
        const QString modifier=QString::fromLatin1(physical.key);
        const QString target=modifier=="cam_9"?"cam_8":"cam_9";
        const quint16 targetRaw=modifier=="cam_9"?58:59;
        const auto verify=[&](bool pass,const char *behavior) {
            const auto message=(modifier+" as modifier: "+QString::fromLatin1(behavior)).toUtf8();check(pass,message.constData());
        };
        WholeFixture f;f.profiles->create("Any physical modifier");f.clear(target);
        f.assign(target,"press","singleAction");f.profiles->setBehavior(modifier,"modifier");
        f.assign(target,"press","nextMarker",modifier);
        verify(f.profiles->save().isEmpty() && f.mappings.size()==2,"committed profile admits chosen physical modifier and target");
        f.report(WholeFixture::buttons({targetRaw,physical.rawKey}));f.drain();
        verify(f.calls["nextMarker"]==1 && !f.calls["singleAction"] && f.nativePresses.isEmpty(),
            "same-report target uses arbitrary modifier and neither original physical action leaks");
        f.report(WholeFixture::buttons({targetRaw}));f.drain();
        verify(f.calls["nextMarker"]==1 && !f.calls["singleAction"],"modifier release cannot replay a still-held target");
        f.report(WholeFixture::buttons({}));f.report(WholeFixture::buttons({targetRaw}));f.drain();
        verify(f.calls["singleAction"]==1,"fresh target press after modifier release restores ordinary mapping");
        f.report(WholeFixture::buttons({}));f.drain();
        const auto stored=f.profiles->committedProfile()["controls"].toObject()[target].toObject()["modifiers"];
        f.profiles->setBehavior(modifier,SpeedEditorProfile::defaultBehavior(modifier));f.profiles->save();
        f.report(WholeFixture::buttons({targetRaw}));f.drain();
        verify(f.calls["singleAction"]==2 && f.profiles->committedProfile()["controls"].toObject()[target].toObject()["modifiers"]==stored,
            "removing modifier preserves dormant bindings and restores ordinary target dispatch");
        f.report(WholeFixture::buttons({}));f.profiles->setBehavior(modifier,"modifier");f.profiles->save();
        f.report(WholeFixture::buttons({physical.rawKey,targetRaw}));f.drain();
        verify(f.calls["nextMarker"]==2 && f.calls["singleAction"]==2 && f.nativePresses.isEmpty(),
            "reenabling arbitrary modifier restores its retained assignment without device restart");
        f.report(WholeFixture::buttons({}));f.drain();
    }
}
