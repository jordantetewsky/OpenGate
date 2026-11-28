// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
#include "../../../../src/platforms/macos/nativepointercommand.h"
namespace {
template<class Check> void checkWholePointerCommand(const Check &check) {
    using Pointer=Unbound::MacNativePointerCommand;
    QObject timeline;
    bool focused=false,active=false;int position=0,resets=0;
    Pointer::Port port;
    port.verified=[] {return true;};
    port.select=[&] {return focused?Pointer::Target{Pointer::Family::Timeline,&timeline,{}}:Pointer::Target{};};
    port.eligible=[](const Pointer::Target &){return QString();};
    port.idle=[&](const Pointer::Target &){return !active;};
    port.begin=[&](const Pointer::Target &){active=true;position=42;};
    port.end=[&](const Pointer::Target &){active=false;++resets;};
    Pointer pointer(port);
    WholeFixture f(true,{},false,[&](const auto &command){return pointer.execute(command);},
        [&](const auto &command){return pointer.inspect(command);});
    f.profiles->create("Pointer command");f.clear("place_on_top");
    f.assign("place_on_top","press","controlGoToMousePointer");
    check(f.profiles->save().isEmpty() && f.mappings.size()==1,
        "pointer mapping saves and admits while customization has focus");
    focused=true;
    check(f.report(WholeFixture::buttons({5}))==WholeFixture::buttons({}),"PLACE ON TOP pointer mapping suppresses native insertion report");
    f.drain();
    check(position==42 && resets==1 && !active && f.calls["controlGoToMousePointer"]==0 && f.nativePresses.isEmpty(),
        "saved profile raw button reaches pointer begin/end, never no-op QAction or native PLACE action");
    f.report(WholeFixture::buttons({}));f.drain();
    f.clear("place_on_top");check(f.profiles->save().isEmpty(),"remove pointer assignment without reopening customization");
    f.assign("place_on_top","press","controlGoToMousePointer");
    check(f.profiles->save().isEmpty() && f.mappings.size()==1,"reassign pointer command immediately in same profile session");
    position=0;f.report(WholeFixture::buttons({5}));
    check(f.profiles->select(Unbound::SpeedEditorProfile::nativeId()).isEmpty(),"switch profile before queued pointer request executes");
    f.drain();
    check(position==0 && resets==1 && f.nativePresses.isEmpty(),"profile switch cancels stale pointer request without native press leak");
    f.report(WholeFixture::buttons({}));f.drain();
    check(f.report(WholeFixture::buttons({5}))==WholeFixture::buttons({5}) && f.nativePresses.contains(5),
        "fresh PLACE press is native after profile switch and release");
}
}
