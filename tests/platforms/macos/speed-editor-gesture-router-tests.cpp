// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorgesturerouter.h"
#include "../../../src/platforms/macos/speededitornativegestures.h"
#include <QCoreApplication>
#include <cstdio>

namespace {
using Router=Unbound::SpeedEditorGestureRouter;
using Session=Unbound::SpeedEditorGestureSession;
struct Detector final : Session {
    Emit emitGesture;
    QList<bool> edges;bool doubles=false,pending=false;Unbound::SpeedEditorGesturePolicy policy;
    Detector(Unbound::SpeedEditorGesturePolicy policy,Emit callback):emitGesture(std::move(callback)),doubles(policy),policy(policy) {}
    void edge(bool pressed) override {edges.append(pressed);}
    bool pendingRecognition() const override {return pending;}
};
struct Fixture {
    QList<std::shared_ptr<Detector>> detectors;
    Router router{[this](Unbound::SpeedEditorGesturePolicy policy,Session::Emit callback) {
        auto detector=std::make_shared<Detector>(policy,std::move(callback));
        detectors.append(detector);return detector;
    }};
    void edge(bool pressed,quintptr device=1,quint64 token=1) {
        router.edge({token,4,device,7,pressed});
    }
};
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    int failures=0;
    const auto check=[&](bool ok,const char *message) {
        if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}
    };
    {
        Fixture f;
        check(f.router.configure(1,true,true),"configure native gesture port");
        f.edge(false);check(f.detectors.first()->edges.isEmpty(),"orphan release never starts a gesture");
        f.edge(true);f.edge(true);f.edge(false);f.edge(false);
        check(f.detectors.first()->edges==QList<bool>{true,false},"repeated physical state does not manufacture taps");
        f.detectors.first()->emitGesture("double_press");
        const auto events=f.router.take();
        check(events.size()==1 && events.first().input.device==1 && events.first().gesture=="double_press",
            "gesture retains physical source and native recognizer result");
        f.edge(true,2);
        check(f.detectors.size()==2 && f.detectors.last()->edges==QList<bool>{true},
            "separate devices never share a double-tap recognizer");
        f.detectors.first()->emitGesture("press");f.detectors.last()->emitGesture("hold");
        const auto separate=f.router.take();
        check(separate.size()==2 && separate[0].input.device==1 && separate[1].input.device==2,
            "pending gestures keep their own source");
        f.router.suspend(true);f.detectors.last()->emitGesture("hold");
        check(f.router.take().isEmpty(),"blocked input cancels delayed recognition");
        f.router.suspend(false);f.edge(false,2);
        check(f.detectors.size()==2,"unblocking does not restart a held key from its release");
        f.edge(true,2);check(f.detectors.size()==3,"first fresh press gets a fresh recognizer");
        auto old=f.detectors.last();f.router.clear();f.router.configure(1,true,true);
        old->emitGesture("double_press");
        check(f.router.take().isEmpty(),"cancelled callback cannot rejoin a reused binding token");
    }
    {
        Fixture f;f.router.configure(1,true,true);f.edge(true);
        f.router.useWheel({1,4,1,7,true});f.edge(false);
        f.detectors.first()->emitGesture("press");
        check(f.router.take().isEmpty(),"held-wheel gesture never becomes a tap on release");
        f.edge(true);
        check(f.detectors.size()==2,"tap after a wheel gesture starts a fresh recognizer");
        Router::Input modified{1,4,1,7,false};modified.modifiers=QStringList{"cut"};
        f.router.edge(modified);f.detectors.last()->emitGesture("press");
        const auto press=f.router.take();
        check(press.size()==1 && press.first().input.modifiers.isEmpty(),
            "release modifier state cannot rewrite the earlier key-down assignment");
        modified.pressed=true;f.router.edge(modified);
        check(f.detectors.size()==3,"a new modifier prevents cross-layer double recognition");
    }
    {
        Fixture f;f.router.configure(1,true,true);
        Router::Input input{1,4,1,7,true};input.pressSequence=1;
        f.router.edge(input,false);const auto single=f.detectors.last();
        check(!single->doubles,"episode Native single policy overrides broader profile double eligibility");
        single->emitGesture("hold");
        check(f.router.recognizedHold(input),"native Hold result marks only the active physical episode recognized");
        f.router.useWheel(input);
        check(f.router.recognizedHold(input) && !f.router.isHeld(input),"wheel use suppresses tap/repeat without erasing recognized native Hold");
        input.pressed=false;f.router.edge(input,true);
        check(f.detectors.last()==single && !f.router.recognizedHold(input),"release cannot change detector policy or retain active Hold recognition");
        input.pressed=true;input.pressSequence=2;f.router.edge(input,true);
        check(f.detectors.last()!=single && f.detectors.last()->doubles && !f.router.recognizedHold(input),
            "fresh custom-double episode selects new policy and resets previous Hold recognition");
        f.router.take();single->emitGesture("double_press");
        check(f.router.take().isEmpty(),"retired episode policy rejects delayed old recognizer result");
        f.detectors.last()->emitGesture("hold");f.router.suspend(true);
        check(!f.router.recognizedHold(input) && f.router.take().isEmpty(),"focus suspension clears recognized native Hold and deferred results together");
        f.router.suspend(false);input.pressed=false;f.router.edge(input,false);
        check(!f.router.recognizedHold(input),"post-cancellation orphan release cannot revive native Hold state");
    }
    {
        Fixture f;f.router.configure(1,false,false);
        for(int i=0;i<1025;++i)f.edge(true);
        check(!f.router.failure().isEmpty() && f.router.take().isEmpty(),
            "immediate delivery overflow cancels batch and reports failure");
        f.edge(true);check(f.router.take().isEmpty(),"overflow remains paused until configuration resets");
        f.router.clear();f.router.configure(1,false,false);f.edge(true);
        check(f.router.failure().isEmpty() && f.router.take().size()==1,"new configuration recovers delivery");
    }
    {
        Fixture f;f.router.configure(1,true,true);f.edge(true);
        for(int i=0;i<1025;++i)f.detectors.first()->emitGesture("hold");
        f.detectors.first()->emitGesture("double_press");
        check(!f.router.failure().isEmpty() && f.router.take().isEmpty(),
            "native callback cannot refill a failed batch");
    }
    {
        Fixture f;f.router.configure(1,true,true);
        for(int device=1;device<=9;++device)f.edge(true,device);
        check(f.detectors.size()==8 && !f.router.failure().isEmpty(),
            "recognizer storage is bounded without evicting an in-flight gesture");
    }
    {
        Fixture f;f.router.configure(1,true,true);
        const Unbound::SpeedEditorGesturePolicy deferred{true,3,true,true},immediate{true,1,false,true};
        Router::Input input{1,4,1,7,true};input.pressSequence=1;f.router.edge(input,deferred);
        const auto first=f.detectors.last();first->pending=true;input.pressed=false;f.router.edge(input,deferred);
        input.pressed=true;input.pressSequence=2;f.router.edge(input,immediate);
        check(f.detectors.last()==first && first->policy.flags==3,"dynamic Native gate cannot replace a detector while its double timer is active");
        input.pressed=false;f.router.edge(input,immediate);first->pending=false;
        input.pressed=true;input.pressSequence=3;f.router.edge(input,immediate);
        check(f.detectors.last()!=first && !f.detectors.last()->policy.deferSingle && f.detectors.last()->policy.flags==1,
            "dynamic Native policy refreshes on fresh down after the native timer ends");
        f.router.take();first->emitGesture("press");check(f.router.take().isEmpty(),"retired dynamic policy cannot deliver stale single");
    }
    // This standalone process is not Resolve. Compilation covers the platform
    // bridge; rejection here is not acceptance of native detector timing.
    check(!Unbound::SpeedEditorNativeGestures::create(true,[](const QString &){}),
        "native construction rejects a process without the supported Resolve image");
    std::printf("speed editor gesture router failures=%d\n",failures);
    return failures?1:0;
}
