// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"

template<class Check> void checkWholeEscNativeWheel(Check check) {
    WholeFixture f(true,{},true);
    f.profiles->create("Mapped Undo with native wheel");
    f.assign("esc","press","editUndo");
    f.profiles->assign("esc","double_press",{{"unassigned",true}});
    f.profiles->assign("esc","hold",{{"unassigned",true}});
    check(f.profiles->save().isEmpty() && f.mappings.size()==1 && f.mappings.first().nativeEscWheel,
        "saved ESC Undo admits untouched Native wheel rows through the assembled runtime");
    const auto saved=f.profiles->committedProfile();
    check(f.report(WholeFixture::buttons({49}))==WholeFixture::buttons({}),"ESC native edge is hidden from original Escape/Undo handling");
    f.drain();
    check(f.calls["editUndo"]==1 && f.nativePresses.isEmpty() && f.filter.nativeEscHeld(1),
        "mapped ESC press executes Undo once while retaining native wheel inhibition");
    f.report(WholeFixture::buttons({}));f.drain();
    check(f.calls["editUndo"]==1 && !f.filter.nativeEscHeld(1),"ESC release ends inhibition without replaying Undo");
    f.report(WholeFixture::buttons({49}));f.drain();
    const auto active=f.profiles->activeId();f.profiles->select("native");
    check(f.filter.nativeEscHeld(1),"switch to Native cannot expose an already owned ESC episode");
    f.report(WholeFixture::buttons({}));f.drain();
    check(f.report(WholeFixture::buttons({49}))==WholeFixture::buttons({49}),"fresh ESC press uses selected Native profile");
    f.report(WholeFixture::buttons({}));f.profiles->select(active);
    check(f.profiles->committedProfile()==saved,"runtime support does not rewrite Native sibling assignments");
    const auto before=f.calls["editUndo"];f.report(WholeFixture::buttons({49}));f.drain();
    check(f.calls["editUndo"]==before+1,"returning to custom profile restores mapped Undo without device restart");
    f.report(WholeFixture::buttons({}));f.drain();
}
