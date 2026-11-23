// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"

template<class Check> void checkWholeWheelLifetime(Check check) {
    using namespace Unbound;
    {
        WholeFixture f;f.profiles->create("Held wheel release");f.clear("trans_dur");
        f.assign("trans_dur","hold_right","zoomIn");f.profiles->save();
        f.report(WholeFixture::buttons({14}));f.drain();
        f.report(WholeFixture::wheel(40960));f.drain();
        check(f.calls["zoomIn"]==16,"held wheel starts bounded delivery");
        f.report(WholeFixture::buttons({}));f.drain();f.drain();f.drain();
        check(f.calls["zoomIn"]==16,"release discards remaining held-wheel backlog");
        check(f.report(WholeFixture::wheel(4096))==WholeFixture::wheel(4096),"released wheel returns to native unchanged");
    }
    {
        WholeFixture f;f.profiles->create("Latched wheel lifetime");f.clear("ripl_owr","mode");
        f.assign("ripl_owr","right","zoomIn");f.assign("ripl_owr","right","nextMarker","cut");
        f.profiles->setBehavior("cut","modifier");f.profiles->save();
        f.report(WholeFixture::buttons({3}));f.drain();
        f.report(WholeFixture::wheel(40960));f.drain();
        f.report(WholeFixture::buttons({}));f.drain();f.drain();f.drain();
        check(f.calls["zoomIn"]==50,"releasing mode button preserves latched wheel backlog");
        f.report(WholeFixture::wheel(40960));f.drain();
        const auto beforeModifier=f.calls["zoomIn"];
        f.report(WholeFixture::buttons({15}));f.report(WholeFixture::buttons({}));
        f.drain();f.drain();f.drain();
        check(f.calls["zoomIn"]==beforeModifier,"modifier press and release between GUI turns cannot revive old wheel commands");
        f.report(WholeFixture::buttons({15}));f.report(WholeFixture::wheel(4096));f.drain();
        check(f.calls["nextMarker"]==5,"fresh wheel input uses modifier assignment");
        f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(40960));f.drain();const auto beforeNative=f.calls["zoomIn"];
        f.report(WholeFixture::buttons({29}));f.report(WholeFixture::buttons({}));
        f.drain();f.drain();f.drain();
        check(f.calls["zoomIn"]==beforeNative,"native JOG exit cancels old mode backlog without a custom key event");
    }
    {
        WholeFixture f;f.profiles->create("Native operation interrupt");f.clear("ripl_owr","mode");
        f.assign("ripl_owr","right","zoomIn");f.profiles->save();
        f.report(WholeFixture::buttons({3}));f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(512));f.drain();
        check(f.calls["zoomIn"]==0,"fractional wheel movement waits for a full step");
        f.report(WholeFixture::buttons({44}));
        check(f.report(WholeFixture::wheel(4096))==WholeFixture::wheel(4096),"native AUDIO LEVEL owns its wheel input");
        f.report(WholeFixture::buttons({}));f.drain();
        f.report(WholeFixture::wheel(512));f.drain();
        check(f.calls["zoomIn"]==0,"native operation interruption retires old fractional wheel motion");
        f.report(WholeFixture::wheel(512));f.drain();
        check(f.calls["zoomIn"]==1,"new fractional wheel motion accumulates after native release");
        f.report(WholeFixture::wheel(40960));f.drain();const auto beforeRoll=f.calls["zoomIn"];
        f.report(WholeFixture::buttons({11}));f.report(WholeFixture::buttons({}));
        f.drain();f.drain();f.drain();
        check(f.calls["zoomIn"]==beforeRoll,"native ROLL interruption retires backlog even when released before the next poll");
    }
}
