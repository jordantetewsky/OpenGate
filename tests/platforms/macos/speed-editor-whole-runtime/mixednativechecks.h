// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
#include "../../../../src/platforms/macos/speededitororiginalsplit.h"

namespace {
Unbound::SpeedEditorOriginalCommands::Resolver mixedNativeProductionCapabilities() {
    return [](const QString &key,const QString &gesture,const Unbound::SpeedEditorNativeSource *) {
        // Exercise the production capability table as if the supported image and
        // MOVE guard checks pass. Keep its real source-protocol gate closed;
        // absence of a resolver port must not manufacture the acceptance failure.
        return Unbound::MacSpeedEditorOriginalSplit::resolve(key,gesture,[]{return QString();},
            [](const QString &id){return id=="speed-editor.native.move";},[]{return false;});
    };
}
}

// Acceptance regression, deliberately starting from Native rather than clear().
// Recognizer emissions and QAction effects are fixture ports. Native sibling
// persistence is verified here; its actual Resolve effect needs the native
// original-gesture adapter and is not inferred from an untouched JSON row.
template<class Check> void checkWholeMixedNativeAssignments(Check check) {
    using namespace Unbound;
    struct Scope {QString label,context;bool modifier=false;};
    const QList<Scope> scopes{{"Application",{},false},{"page","Edit",false},
        {"panel","EditTimeline",false},{"modifier",{},true}};
    const auto gestures=SpeedEditorProfile::gestures("actions");
    for(const auto &physical:SpeedEditorPhysicalKeys::inventory)for(const auto &scope:scopes)
        for(const auto &gesture:gestures) {
            const QString key=QString::fromLatin1(physical.key);
            const auto verify=[&](bool pass,const char *behavior) {
                const auto message=(key+" / "+scope.label+" / "+gesture+": "+QString::fromLatin1(behavior)).toUtf8();
                check(pass,message.constData());
            };
            WholeFixture f(true,{},false,{},{},mixedNativeProductionCapabilities());
            f.context={{"EditTimeline","Edit"},"mixed-native-timeline",{}};
            verify(f.profiles->create("One assignment from Native").isEmpty(),"create starts from Native defaults");
            // A native JOG/SHUTTLE/SCROLL key is changed to button actions through
            // the same role editor that exposes its five action rows. No row is
            // cleared or disabled as a prerequisite to assigning the chosen one.
            verify(f.profiles->setBehavior(key,"actions").isEmpty(),"select action role without clearing gestures");
            const QString modifier=scope.modifier?(key=="cut"?QString("esc"):QString("cut")):QString();
            const quint16 modifierRaw=key=="cut"?49:15;
            if(scope.modifier)verify(f.profiles->setBehavior(modifier,"modifier").isEmpty(),"choose held modifier");
            f.assign(key,gesture,"singleAction",modifier,scope.context);
            verify(f.profiles->save().isEmpty(),"save one changed gesture");
            const auto saved=f.profiles->committedProfile();
            SpeedEditorProfiles reopened(f.directory.path()+"/profiles.json");
            verify(reopened.error().isEmpty() && reopened.committedProfile()==saved,"reopen exact committed assignment");
            SpeedEditorRuntimeBindings bindings(saved);
            const QStringList modifiers=scope.modifier?QStringList{modifier}:QStringList();
            bool siblingsNative=true;
            for(const auto &sibling:gestures)if(sibling!=gesture)
                siblingsNative= siblingsNative && bindings.resolve(key,sibling,f.context.ids,modifiers).kind==SpeedEditorRuntimeBindings::Kind::Native;
            verify(siblingsNative,"untouched sibling rows retain Native resolution");
            bool published=false;for(const auto &mapping:f.mappings)if(mapping.logicalKey==physical.rawKey)published=true;
            verify(published,"one changed gesture is admitted with Native siblings");
            const auto exercise=[&] {
                const auto down=scope.modifier?WholeFixture::buttons({physical.rawKey,modifierRaw}):WholeFixture::buttons({physical.rawKey});
                const auto up=scope.modifier?WholeFixture::buttons({modifierRaw}):WholeFixture::buttons({});
                f.report(down);f.drain();
                if(gesture=="press" || gesture=="double_press") {
                    f.report(up);f.drain();
                    if(gesture=="double_press") {f.report(down);f.report(up);f.drain();}
                    if(!f.detectors.isEmpty())f.detectors.last()->deliver(gesture);
                    f.drain();
                } else {
                    if(!f.detectors.isEmpty())f.detectors.last()->deliver("hold");
                    f.drain();
                    if(gesture=="hold_left" || gesture=="hold_right") {
                        f.report(WholeFixture::wheel(gesture=="hold_left"?-4096:4096));f.drain();
                    }
                }
                f.report(WholeFixture::buttons({}));f.drain();
            };
            exercise();
            const int expected=gesture=="hold_left" || gesture=="hold_right"?5:1;
            verify(f.calls["singleAction"]==expected && !f.nativePresses.contains(physical.rawKey),
                "changed gesture dispatches its assignment without original raw-key fallthrough");
            verify(f.profiles->committedProfile()==saved,"runtime never rewrites sibling assignments");
        }
}

template<class Check> void checkWholeMixedNativeModeDirections(Check check) {
    using namespace Unbound;
    for(const auto &physical:SpeedEditorPhysicalKeys::inventory) {
        if(!SpeedEditorPhysicalKeys::nativeWheelMode(physical.rawKey))continue;
        const QString key=QString::fromLatin1(physical.key);
        for(const QString &scope:{QString(),QString("Edit"),QString("EditTimeline")})
            for(const QString &gesture:{QString("left"),QString("right")}) {
                const auto verify=[&](bool pass,const char *behavior) {
                    const auto message=(key+" / "+(scope.isEmpty()?QString("Application"):scope)+" / "+gesture+": "+behavior).toUtf8();
                    check(pass,message.constData());
                };
                WholeFixture f(true,{},false,{},{},mixedNativeProductionCapabilities());f.context={{"EditTimeline","Edit"},"mixed-mode-timeline",{}};
                f.profiles->create("One native dial direction");f.assign(key,gesture,"singleAction",{},scope);
                verify(f.profiles->save().isEmpty(),"save one native-mode direction without changing the other");
                const auto saved=f.profiles->committedProfile();
                SpeedEditorRuntimeBindings bindings(saved);
                verify(bindings.resolve(key,gesture=="left"?"right":"left",f.context.ids).kind==SpeedEditorRuntimeBindings::Kind::Native,
                    "opposite dial direction remains Native");
                bool published=false;for(const auto &mapping:f.mappings)if(mapping.logicalKey==physical.rawKey)published=true;
                verify(published,"one changed mode direction is admitted with Native opposite direction");
                f.report(WholeFixture::buttons({physical.rawKey}));f.report(WholeFixture::buttons({}));f.drain();
                f.report(WholeFixture::wheel(gesture=="left"?-4096:4096));f.drain();
                verify(f.calls["singleAction"]==5 && !f.nativePresses.contains(physical.rawKey),
                    "changed mode direction dispatches assigned command after key release");
                const quint16 exit=physical.rawKey==29?30:29;
                f.report(WholeFixture::buttons({exit}));f.report(WholeFixture::buttons({}));f.drain();
                verify(f.report(WholeFixture::wheel(4096))==WholeFixture::wheel(4096),"another Native mode exits the custom latch");
                verify(f.profiles->committedProfile()==saved,"mode execution leaves untouched Native assignment unchanged");
            }
    }
}
