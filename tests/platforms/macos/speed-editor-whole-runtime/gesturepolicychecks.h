// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
#include "../../../../src/platforms/macos/speededitororiginalsplit.h"

template<class Check> void checkWholeGesturePolicy(Check check) {
    using namespace Unbound;
    {
        WholeFixture f;f.profiles->create("Explicit Disabled double");f.clear("cam_9");
        f.assign("cam_9","press","singleAction");
        f.profiles->assign("cam_9","double_press",{{"disabled",true}},{},"EditTimeline");f.profiles->save();
        check(f.mappings.size()==1 && f.mappings.first().pairedEdges && !f.detectors.isEmpty() && f.detectors.first()->doubles,
            "Disabled double requires paired double recognition to suppress a doublet rather than firing two singles");
        f.report(WholeFixture::buttons({59}));f.report(WholeFixture::buttons({}));f.drain();
        check(!f.calls["singleAction"] && f.detectors.last()->doubles,"first tap waits for native detector while Disabled double arbitration is active");
        f.detectors.last()->deliver("press");f.drain();
        check(f.calls["singleAction"]==1,"ordinary recognized single retains its independent custom assignment");
        for(int i=0;i<2;++i){f.report(WholeFixture::buttons({59}));f.report(WholeFixture::buttons({}));}
        f.drain();f.detectors.last()->deliver("double_press");f.drain();
        check(f.calls["singleAction"]==1 && f.nativePresses.isEmpty(),"recognized Disabled double executes neither custom single nor original physical action");
        f.changeContext({{"ColorNodes"},"color-owner",{}});
        f.report(WholeFixture::buttons({59}));f.report(WholeFixture::buttons({}));f.drain();
        check(f.calls["singleAction"]==2,"outside Disabled double context an unassigned double restores immediate single policy");
        f.detectors.last()->deliver("press");f.drain();check(f.calls["singleAction"]==2,"ordinary single works after leaving scoped Disabled double assignment");
    }
    {
        WholeFixture f(true,{},false,{},{},[](const auto &key,const auto &gesture,const Unbound::SpeedEditorNativeSource *) {
            // Production source protocol remains unavailable. Only its verified
            // NoAction double is needed; no original physical effect is admitted.
            return MacSpeedEditorOriginalSplit::resolve(key,gesture,[]{return QString();},
                [](const QString &){return false;},[]{return false;});
        });
        f.profiles->create("Native no-action sibling");f.clear("split");f.assign("split","press","singleAction");
        f.profiles->assign("split","double_press",{{"native",true}});f.profiles->save();
        check(f.mappings.size()==1,"verified original no-action double can coexist with custom single without admitting source protocol effects");
        f.changeContext({{}, {}, "native-focus-unavailable"});
        f.report(WholeFixture::buttons({47}));f.report(WholeFixture::buttons({}));f.drain();
        if(!f.detectors.isEmpty())f.detectors.last()->deliver("press");f.drain();
        check(f.calls["singleAction"]==1 && f.nativePresses.isEmpty(),"original NoAction sibling does not make Application custom command depend on native focus");
    }
}
