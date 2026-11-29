// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
#include "../../../../src/platforms/macos/speededitororiginalfullview.h"
#include "../../../../src/platforms/macos/speededitornativegestures.h"

// Actual macOS FULL VIEW resolver/command plus shared ownership/recognition.
// Native effects, source observation and timer emissions are injected. The two
// unsupported held-wheel rows are explicitly cleared in this body/timing fixture;
// this is not full-family Native-default/one-gesture acceptance.
template<class Check> void checkWholeOriginalFullView(Check check) {
    using namespace Unbound;
    namespace Native=MacSpeedEditorOriginalFullView;
    bool fullscreen=true;int singles=0,doubles=0;
    const auto snapshot=[&]{return Native::Snapshot{true,fullscreen,2,7,8};};
    Native::Command command({[]{return QString();},snapshot,[&](bool twice) {
        if(twice)++doubles;else {++singles;fullscreen=!fullscreen;}
    }});
    WholeFixture f(true,{},false,[&](const auto &identity) {
        if(!Native::handles(identity))return f.dispatch.execute(identity);
        const auto effect=command.execute(identity);WholeDispatch::Result result;
        result.status=effect.ok?WholeDispatch::Status::Invoked:WholeDispatch::Status::Unavailable;
        result.reason=effect.reason;return result;
    },{},[&](const QString &key,const QString &gesture,const SpeedEditorNativeSource *source) {
        return Native::resolve(key,gesture,[]{return QString();},snapshot,[]{return true;},source);
    });
    f.nativeSource=[](std::uint16_t,SpeedEditorNativeSource::Observation){return SpeedEditorNativeSource{45,true,true};};
    f.profiles->create("FULL VIEW body and native timing");f.clear("full_view");
    for(const auto &gesture:{"press","double_press","hold"})f.profiles->assign("full_view",gesture,{{"native",true}});
    f.profiles->save();check(f.mappings.size()==1,"FULL VIEW timing fixture admits verified bodies with unsupported wheel rows explicitly cleared");
    const auto down=[&]{f.report(WholeFixture::buttons({45}));f.drain();};
    const auto up=[&]{f.report(WholeFixture::buttons({}));f.drain();};
    const auto signal=[&](int method,int result,bool down) {
        const auto detector=f.detector();if(!detector)return;
        const auto gesture=SpeedEditorNativeGestures::signalGesture(method,result,down,detector->policy);
        if(!gesture.isEmpty())detector->deliver(gesture);f.drain();
    };
    down();const auto first=f.detector();first->pending=true;up();fullscreen=false;down();
    check(f.detector()==first && first->policy.flags==3 && first->policy.deferSingle,
        "FULL VIEW retains flags3 while native timer is active even after fullscreen becomes false");
    signal(1,2,true);first->pending=false;
    check(doubles==1 && !singles,"already recognized native Double still executes actual double adapter when fullscreen is now false");up();
    down();check(f.detector()!=first && f.detector()->policy.flags==1 && !f.detector()->policy.deferSingle,
        "fresh FULL VIEW press after timer completion refreshes to native flags1/gate0");
    signal(0,1,true);signal(0,3,true);
    check(singles==2 && doubles==1,"native gate0 press and later native Hold invoke the same original slot twice without fabricated deduplication");up();
    fullscreen=false;f.assign("full_view","double_press","zoomIn");f.profiles->save();
    down();signal(0,1,true);up();down();signal(1,2,true);
    check(f.detector()->policy.flags==3 && f.detector()->policy.deferSingle && f.calls["zoomIn"]==1 && singles==2 && doubles==1,
        "custom FULL VIEW double defers first single and replaces original double without executing either native action");
    up();fullscreen=false;f.profiles->assign("full_view","double_press",{{"native",true}});f.assign("full_view","press","zoomOut");f.profiles->save();
    down();signal(0,1,true);signal(0,3,true);
    check(!f.detector()->policy.deferSingle && f.calls["zoomOut"]==1 && singles==3,
        "custom Single preserves supplied Native gate0 and untouched Native Hold remains a separate original outcome");up();
    fullscreen=false;f.profiles->assign("full_view","press",{{"native",true}});f.assign("full_view","hold","zoomIn");f.profiles->save();
    down();signal(0,1,true);signal(0,3,true);
    check(!f.detector()->policy.deferSingle && singles==4 && f.calls["zoomIn"]==2,
        "custom Hold replaces only the held original outcome while untouched Native gate0 Single remains on down");up();
    fullscreen=false;f.profiles->assign("full_view","hold",{{"disabled",true}});f.profiles->save();
    down();signal(0,1,true);signal(0,3,true);
    check(!f.detector()->policy.deferSingle && singles==5 && f.calls["zoomIn"]==2,
        "Disabled Hold suppresses that outcome without deleting the distinct untouched Native gate0 Single");up();
    check(f.nativePresses.isEmpty(),"owned FULL VIEW body fixture never forwards the original raw button alongside mapped routing");
}
