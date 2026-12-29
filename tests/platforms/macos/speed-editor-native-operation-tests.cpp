// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cassert>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include "speed-editor-native-operation-fixture.h"
#include "speed-editor-operation-source-checks.h"

namespace {
using namespace Unbound::MacSpeedEditorNativeOperation;
using NativeOperationFixture::Fixture;
void normalOperations() {
    const QStringList ids{"speed-editor.native.move","speed-editor.native.roll","speed-editor.native.audio-level",
        "speed-editor.native.trim-in","speed-editor.native.trim-out",
        "speed-editor.native.slip-source","speed-editor.native.slip-destination",
        "speed-editor.native.transition-duration","speed-editor.native.slide"};
    for(const auto &id:ids) {
        Fixture f;Session session(f.api());
        assert(session.begin(id).ok && session.pending() && f.begins==1);
        assert(!session.begin(id).ok && f.begins==1);
        assert(session.update(2048,1).ok && f.updates==0);
        assert(session.update(2048,1).ok && f.updates==1 && f.lastDelta==1);
        assert(session.update(-4096,2).ok && f.updates==2 && f.lastDelta==-2);
        assert(session.finish().ok && !session.pending() && f.ends==1);
        assert(session.finish().ok && f.ends==1);
        assert(!session.update(4096,1).ok && f.updates==2);
    }
}
void groupedMoveBoundary() {
    Fixture f;
    auto api=f.api();
    int captured=0,completed=0,ended=0;
    int preview=0,cleared=0;
    api.captureEdit=[&](Operation selected,const Snapshot &state) -> EditCompletion {
        assert(state.transaction && state.compound);
        assert(selected==Operation::Move || selected==Operation::TrimIn);
        ++captured;
        return {[&,expected=f.ends]{
            assert(f.value.transaction && f.ends==expected);
            ++completed;
            return true;
        },[&,selected](int delta){
            if(selected==Operation::Move)preview+=delta;
        },[&]{++cleared;}};
    };
    api.editCompleted=[&]{assert(!f.value.transaction);++ended;};
    Session session(api);
    assert(session.begin(Operation::Move).ok);
    for(int i=0;i<20;++i)assert(session.update(4096,1).ok);
    assert(captured==1 && !completed && !ended);
    assert(preview==20 && !cleared);
    assert(session.update(-4096,1).ok && preview==19);
    assert(session.finish().ok && session.finish().ok);
    assert(completed==1 && ended==1);
    assert(cleared==1);
    assert(session.begin(Operation::TrimIn).ok);
    for(int i=0;i<20;++i)assert(session.update(4096,1).ok);
    assert(captured==2 && completed==1 && ended==1);
    assert(session.finish().ok && session.finish().ok);
    assert(captured==2 && completed==2 && ended==2);
    assert(session.begin(Operation::AudioLevel).ok && session.finish().ok);
    assert(captured==2 && completed==2 && ended==2);
    assert(session.begin(Operation::Move).ok && session.update(4096,1).ok);
    assert(preview==20 && cleared==2);
    f.deleteOwner();
    assert(!session.update(4096,1).ok && !session.pending());
    assert(preview==20 && cleared==3 && completed==2);
}
void admissionAndMovement() {
    Fixture f;Session session(f.api());
    assert(!session.begin("move").ok && f.begins==0);
    f.value.player=1;assert(!session.begin(Operation::Move).ok && f.begins==0);f.value.player=0;
    f.value.transaction=1;assert(!session.begin(Operation::Roll).ok && f.begins==0);f.value.transaction=0;
    f.value.alternate=1;assert(!session.begin(Operation::Roll).ok && f.begins==0);f.value.alternate=-1;
    f.value.currentPage=15;assert(!session.begin(Operation::AudioLevel).ok && f.begins==0);f.value.currentPage=2;
    f.targets=false;assert(!session.begin(Operation::Move).ok && !session.pending() && f.ends==0);
    f.targets=true;assert(session.begin(Operation::Move).ok);
    assert(!session.update(4096,std::numeric_limits<double>::infinity()).ok && f.updates==0);
    assert(!session.update(4096,257).ok && f.updates==0);
    assert(session.update(2048,1).ok && f.updates==0);
    assert(session.update(2048,1).ok && f.lastDelta==1);
    f.value.currentPage=17;
    assert(!session.update(4096,1).ok && f.updates==1 && f.ends==1 && !session.pending());
}
void trimAndSlipContexts() {
    for(const auto selected:{Operation::TrimIn,Operation::TrimOut,Operation::SlipSource,Operation::SlipDestination,Operation::Slide}) {
        Fixture f;f.value.currentPage=17;Session session(f.api());
        assert(session.begin(selected).ok && f.value.kind==int(selected));
        f.value.currentPage=2;
        assert(!session.update(4096,1).ok && f.updates==0 && f.ends==1 && !session.pending());
    }
    for(const auto selected:{Operation::TrimIn,Operation::TrimOut}) {
        Fixture f;auto api=f.api();Session session([&] {
            api.sourcePlayer=[](int){return Unbound::MacSpeedEditorSourcePlayer::Observation{true,{},0};};
            return api;
        }());
        // The saved player was not captured before BEGIN. It cannot receive
        // motion, but the different current address permits native END.
        f.duringBegin=[&]{f.value.player=0x1000;};
        assert(!session.begin(selected).ok && !session.pending() && f.ends==1 && f.updates==0);
    }
    for(const auto selected:{Operation::SlipSource,Operation::SlipDestination,Operation::Slide}) {
        Fixture f;Session session(f.api());f.targets=false;
        // Native Cut context exclusions may leave begin with no transaction.
        assert(!session.begin(selected).ok && !session.pending() && f.ends==0);
    }
}
void sourceViewerTrimLifetime() {
    using Player=Unbound::MacSpeedEditorSourcePlayer::Observation;
    for(const auto selected:{Operation::TrimIn,Operation::TrimOut}) {
        Fixture f;auto api=f.api();
        alignas(QObject) std::byte storage[sizeof(QObject)];
        auto *original=new (storage) QObject;
        QObject other;
        Player current{true,original,11};
        api.sourcePlayer=[&](int page){return page==2?current:Player{};};
        api.sourcePlayerStillOwnsModel=[](const Player &captured){return bool(captured.object) && captured.model==11;};
        Session session(api);
        f.duringBegin=[&]{f.value.player=reinterpret_cast<std::uintptr_t>(original);};
        assert(session.begin(selected).ok && session.pending());
        assert(session.update(4096,1).ok && f.updates==1);
        current={true,&other,22};
        assert(session.update(4096,1).ok && f.updates==1 && session.pending());
        current={true,original,11};
        assert(session.update(4096,1).ok && f.updates==2);
        original->~QObject();
        auto *successor=new (storage) QObject;
        current={true,successor,33};
        assert(!session.update(4096,1).ok && f.updates==2);
        assert(!session.finish().ok && session.pending() && f.ends==0);
        current={true,&other,22};
        assert(session.finish().ok && !session.pending() && f.ends==1);
        current={true,successor,11};
        f.duringBegin=[&]{f.value.player=reinterpret_cast<std::uintptr_t>(successor);};
        assert(session.begin(selected).ok);
        f.value.currentPage=17;
        assert(!session.update(4096,1).ok && !session.pending() && f.ends==2 && f.updates==2);
        successor->~QObject();
    }
}
void retainedPreparation() {
    enum Scenario {Normal,Throw,ChangePage,ReplaceCompound,DeleteOwner,DeferredEnd};
    for(const auto scenario:{Normal,Throw,ChangePage,ReplaceCompound,DeleteOwner,DeferredEnd}) {
        Fixture f;auto api=f.api();Session *active=nullptr;int preparations=0;
        const std::weak_ptr<int> original=f.compound;
        api.prepare=[&](QPointer<QObject> owner,Operation selected,const Snapshot &expected) {
            ++preparations;
            assert(owner==f.owner && selected==Operation::TransitionDuration);
            assert(expected.transaction==f.value.transaction && expected.kind==5 && f.compound.use_count()==2);
            switch(scenario) {
                case Normal:break;
                case Throw:throw std::runtime_error("prepare");
                case ChangePage:f.value.currentPage=17;break;
                case ReplaceCompound:
                    f.compound=std::make_shared<int>(1);
                    f.value.compound=reinterpret_cast<std::uintptr_t>(f.compound.get());
                    assert(!original.expired());break;
                case DeleteOwner:f.deleteOwner();break;
                case DeferredEnd:
                    assert(active->finish().ok && active->pending() && f.ends==0);break;
            }
        };
        Session session(std::move(api));active=&session;
        const auto result=session.begin("speed-editor.native.transition-duration");
        assert(preparations==1 && f.begins==1 && f.updates==0);
        if(scenario==Normal) {
            assert(result.ok && result.active);
            assert(session.update(4096,1).ok && f.lastDelta==1);
            assert(session.finish().ok && f.ends==1);
        } else if(scenario==ReplaceCompound || scenario==DeleteOwner) {
            assert(!result.ok && !result.active && f.ends==0);
        } else {
            assert(result.ok==(scenario==DeferredEnd) && !result.active && f.ends==1);
        }
    }
}
void lifetimeAndOwnership() {
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Move).ok);
        const std::weak_ptr<int> old=f.compound;
        f.compound=std::make_shared<int>(1);
        f.value.compound=reinterpret_cast<std::uintptr_t>(f.compound.get());
        // A recycled scope address and matching UI kind cannot impersonate its
        // predecessor: the retained native compound handle remains distinct.
        assert(!old.expired());
        assert(!session.update(4096,1).ok && !session.pending() && f.updates==0 && f.ends==0);
        assert(old.expired());
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Move).ok);
        f.value.transaction=0x9999;
        assert(!session.update(4096,1).ok && !session.pending() && f.updates==0 && f.ends==0);
        assert(session.finish().ok && f.ends==0);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Roll).ok);
        f.readable=false;
        assert(!session.update(4096,1).ok && session.pending() && f.updates==0);
        assert(!session.finish().ok && session.pending() && f.ends==0);
        f.readable=true;assert(session.finish().ok && f.ends==1);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::AudioLevel).ok);
        f.deleteOwner();assert(session.finish().ok && !session.pending() && f.ends==0);
    }
    {
        Fixture f;Session session(f.api());f.duringBegin=[&]{f.deleteOwner();};
        assert(!session.begin(Operation::Roll).ok && !session.pending() && f.ends==0);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Move).ok);
        f.duringUpdate=[&]{f.deleteOwner();};
        assert(!session.update(4096,1).ok && !session.pending() && f.ends==0);
    }
}
void missingCutRestoreTarget() {
    for(const bool required:{false,true}) {
        Fixture f;f.value.currentPage=17;Session session(f.api());
        assert(session.begin(Operation::TransitionDuration).ok);
        f.value.cutRestoreRequired=required;f.value.cutRestoreTarget=0;
        const auto ended=session.finish();
        if(!required) {assert(ended.ok && !ended.active && f.ends==1);continue;}
        assert(!ended.ok && ended.active && f.ends==0 &&
            ended.reason=="native-operation-cut-restore-target-unavailable");
        assert(f.compound.use_count()==2 && !session.begin(Operation::Roll).ok);
        f.value.currentPage=2;
        assert(!session.update(4096,1).ok && f.updates==0 && f.ends==0 && session.pending());
        f.value.cutRestoreTarget=0x3450;
        assert(session.finish().ok && !session.pending() && f.ends==1 && f.compound.use_count()==1);
    }
    Fixture f;f.value.currentPage=17;Session session(f.api());
    assert(session.begin(Operation::TransitionDuration).ok);
    f.value.cutRestoreRequired=true;
    assert(!session.finish().ok && session.pending() && f.ends==0);
    f.compound=std::make_shared<int>(2);f.value.compound=reinterpret_cast<std::uintptr_t>(f.compound.get());
    f.value.cutRestoreTarget=0x3450;
    assert(!session.finish().ok && !session.pending() && f.ends==0);
}
void exceptionsAndDeferredRelease() {
    {
        Fixture f;Session session(f.api());f.throwBegin=true;
        assert(!session.begin(Operation::Move).ok && !session.pending() && f.ends==1);
    }
    {
        Fixture f;Session session(f.api());f.throwBegin=true;
        f.duringBegin=[&]{f.value.kind=-1;};
        assert(!session.begin(Operation::Move).ok && !session.pending() && f.ends==1);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Roll).ok);f.throwUpdate=true;
        assert(!session.update(4096,1).ok && !session.pending() && f.updates==1 && f.ends==1);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::AudioLevel).ok);
        f.throwEnd=true;f.endCompletes=false;
        assert(!session.finish().ok && session.pending() && f.ends==1);
        f.throwEnd=false;f.endCompletes=true;
        assert(session.finish().ok && !session.pending() && f.ends==2);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Move).ok);
        f.duringUpdate=[&] {
            assert(!session.update(4096,1).ok);
            assert(session.finish().ok && session.pending() && f.ends==0);
        };
        assert(session.update(4096,1).ok && !session.pending() && f.updates==1 && f.ends==1);
    }
    {
        Fixture f;auto *session=new Session(f.api());assert(session->begin(Operation::Roll).ok);
        f.duringUpdate=[&] {delete session;session=nullptr;};
        const auto result=session->update(4096,1);
        assert(result.ok && !result.active && !session && f.updates==1 && f.ends==1);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Roll).ok);
        f.value.kind=int(Operation::Move);
        assert(!session.update(4096,1).ok && session.pending() && f.updates==0);
        assert(session.finish().ok && !session.pending() && f.ends==1);
    }
    {
        Fixture f;Session session(f.api());assert(session.begin(Operation::Move).ok);f.throwEnd=true;
        assert(!session.finish().ok && !session.pending() && f.ends==1);
        assert(session.finish().ok && f.ends==1);
    }
    {
        Fixture f;auto *session=new Session(f.api());
        f.duringBegin=[&] {delete session;session=nullptr;};
        const auto result=session->begin(Operation::AudioLevel);
        assert(result.ok && !result.active && !session && f.begins==1 && f.ends==1);
    }
}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    // The fixture executable is not Resolve. Repeated capability checks cache
    // and preserve failure; they cannot reach any native entry or lazy resolver.
    assert(!supports("speed-editor.native.move") && !supports("speed-editor.native.move"));
    groupedMoveBoundary();
    normalOperations();admissionAndMovement();trimAndSlipContexts();sourceViewerTrimLifetime();retainedPreparation();
    lifetimeAndOwnership();missingCutRestoreTarget();exceptionsAndDeferredRelease();
    checkOperationSourcePreparation();
    std::puts("PASS native operation lifecycle: guarded begin, raw JOG, native release, ownership, exceptions and destruction");
}
