// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
template<class Check> void checkWholeHoldRepeat(Check check) {
    using namespace Unbound;
    WholeFixture f;f.profiles->create("Repeat selected Hold");f.clear("cam_1");
    const QJsonObject assignment{{"command","holdAction"},{"repeat_per_second",10}};
    check(f.profiles->assign("cam_1","press",assignment).contains("Hold"),"repeat cannot be saved on a single press");
    check(f.profiles->assign("cam_1","hold",{{"command","holdAction"},{"repeat_per_second",0}}).contains("rate"),"zero repeat rate is rejected");
    check(f.profiles->assign("cam_1","hold",assignment).isEmpty() && f.profiles->save().isEmpty(),"save configurable Hold repeat on arbitrary button");
    check(SpeedEditorProfile::controlsVersion(f.profiles->committedProfile()["controls"].toObject())==4,"repeat settings use version four export");
    SpeedEditorProfiles restored(f.directory.path()+"/profiles.json");
    check(restored.error().isEmpty() && restored.committedProfile()==f.profiles->committedProfile(),"repeat survives profile reload");
    f.report(WholeFixture::buttons({51}));f.drain();f.repeatNow=1000000000LL;f.drain();
    check(f.calls["holdAction"]==0,"elapsed time alone cannot invent native hold recognition");
    f.detectors.last()->deliver("hold");f.drain();
    check(f.calls["holdAction"]==1,"native hold emission runs initial action once");
    f.repeatNow+=99000000;f.drain();check(f.calls["holdAction"]==1,"no repeat before saved interval");
    f.repeatNow+=1000000;f.drain();check(f.calls["holdAction"]==2,"ten-per-second repeats after one hundred milliseconds");
    f.repeatNow+=10000000000LL;f.drain();check(f.calls["holdAction"]==3,"GUI stall produces one tick without catch-up burst");
    f.report(WholeFixture::buttons({}));f.repeatNow+=1000000000LL;f.drain();
    check(f.calls["holdAction"]==3,"physical release cancels due repetition before dispatch");
    f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
    f.report(WholeFixture::wheel(4096));f.drain();const auto beforeWheel=f.calls["holdAction"];
    f.repeatNow+=1000000000LL;f.drain();check(f.calls["holdAction"]==beforeWheel,"using held wheel cancels repeating Hold action");
    f.report(WholeFixture::buttons({}));f.drain();
    f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
    const auto beforeContext=f.calls["holdAction"];f.context={{"ColorNodes"},"different-owner",{}};f.repeatNow+=1000000000LL;f.drain();
    check(f.calls["holdAction"]==beforeContext,"context switch cancels repetition even without new physical input");
    f.report(WholeFixture::buttons({}));f.drain();
    f.profiles->setBehavior("cut","modifier");f.profiles->save();
    f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
    const auto beforeModifier=f.calls["holdAction"];f.report(WholeFixture::buttons({51,15}));f.repeatNow+=1000000000LL;f.drain();
    check(f.calls["holdAction"]==beforeModifier,"changing held modifier cancels previous repeating assignment");
    f.report(WholeFixture::buttons({}));f.drain();f.report(WholeFixture::buttons({51}));f.drain();f.detectors.last()->deliver("hold");f.drain();
    const auto beforeDisconnect=f.calls["holdAction"];f.filter.retire(1);f.repeatNow+=1000000000LL;f.drain();
    check(f.calls["holdAction"]==beforeDisconnect,"retiring physical device cancels repeat before action dispatch");
}
