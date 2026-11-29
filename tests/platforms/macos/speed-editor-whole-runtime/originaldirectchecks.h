// SPDX-License-Identifier: MIT
#pragma once
#include "fixture.h"
#include "../../../../src/platforms/macos/speededitororiginaldirect.h"
#include "../../../../src/platforms/macos/speededitornativegestures.h"

// Real direct-family resolver and Command, with source admission/native effects
// injected and unsupported wheel rows cleared. This checks arbitration, not
// complete direct-family Native wheel/source fidelity.
template<class Check> void checkWholeOriginalDirectArbitration(Check check) {
    using namespace Unbound;
    namespace Native=MacSpeedEditorOriginalDirect;
    QObject owner;int effects=0;
    Native::Command command({[]{return QString();},[&]{return QPointer<QObject>(&owner);},[&](const Native::Body &,QObject *){++effects;}});
    WholeFixture f(true,{},false,[&](const auto &identity) {
        if(!Native::bodyForCommand(identity))return f.dispatch.execute(identity);
        const auto effect=command.execute(identity);WholeDispatch::Result result;
        result.status=effect.ok?WholeDispatch::Status::Invoked:WholeDispatch::Status::Unavailable;result.reason=effect.reason;return result;
    },{},[](const QString &key,const QString &gesture,const SpeedEditorNativeSource *source) {
        return Native::resolve(key,gesture,[]{return QString();},[](const QString &key){return key=="cut";},source);
    });
    f.nativeSource=[](std::uint16_t,SpeedEditorNativeSource::Observation){return SpeedEditorNativeSource{15,true,true};};
    f.profiles->create("Direct native gesture arbitration");f.clear("cut");
    for(const auto &gesture:{"press","double_press"})f.profiles->assign("cut",gesture,{{"native",true}});
    f.assign("cut","hold","zoomIn");f.profiles->save();
    const auto down=[&]{f.report(WholeFixture::buttons({15}));f.drain();};
    const auto up=[&]{f.report(WholeFixture::buttons({}));f.drain();};
    const auto signal=[&](int method,int result,bool pressed) {
        const auto detector=f.detector();if(!detector)return;
        const auto gesture=SpeedEditorNativeGestures::signalGesture(method,result,pressed,detector->policy);
        if(!gesture.isEmpty())detector->deliver(gesture);f.drain();
    };
    down();signal(0,1,true);signal(0,3,true);
    check(f.detector()->policy.deferSingle && f.calls["zoomIn"]==1 && !effects,
        "custom Hold on a direct raw-down family defers original single and replaces the held outcome without native action alongside it");up();
    down();up();signal(0,1,false);
    check(effects==1 && f.calls["zoomIn"]==1,"short tap still invokes untouched original direct-family single once");
    f.profiles->assign("cut","hold",{{"disabled",true}});f.profiles->save();down();signal(0,1,true);signal(0,3,true);up();
    check(effects==1 && f.calls["zoomIn"]==1,"Disabled Hold on a direct family suppresses the long-press original action");
    f.profiles->assign("cut","hold",{{"native",true}});f.assign("cut","double_press","zoomOut");f.profiles->save();down();signal(0,3,true);up();
    check(effects==2 && !f.calls["zoomOut"],"custom double arbitration retains one original direct-family action for an untouched Native long press");
    check(f.nativePresses.isEmpty(),"direct-family body fixture suppresses raw native input throughout arbitration");
}
