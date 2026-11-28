// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include "../../../src/platforms/macos/nativepointercommand.h"

namespace {
using Adapter=Unbound::MacNativePointerCommand;
using Status=Adapter::Status;
struct Fixture {
    QObject owner,other;
    Adapter::Target target{Adapter::Family::Timeline,&owner,{}};
    bool verified=true,active=false,failCleanup=false;
    QString rejection;
    int began=0,ended=0;
    QObject *endedOwner=nullptr;
    std::function<void()> duringBegin;
    Adapter::Port port() {
        return {[this]{return verified;},[this]{return target;},
            [this](const Adapter::Target &){return rejection;},
            [this](const Adapter::Target &){return !active;},
            [this](const Adapter::Target &){++began;active=true;if(duringBegin)duringBegin();},
            [this](const Adapter::Target &value){++ended;endedOwner=value.owner;if(!failCleanup)active=false;}};
    }
};
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    int checks=0,failures=0;
    auto check=[&](bool ok,const char *message){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    Adapter::Command command;command.id="native.controlGoToMousePointer";command.nativeId="controlGoToMousePointer";
    check(Adapter::handles(command),"application pointer identity is handled");
    auto other=command;other.nativeId="controlPlay";
    check(!Adapter::handles(other),"unrelated command is not intercepted");
    other=command;other.context.id="EditTimeline";
    check(!Adapter::handles(other),"context-specific descriptor is not conflated with application identity");
    Fixture f;Adapter adapter(f.port());
    check(adapter.inspect(command).status==Status::Supported,"idle exact target resolves without action");
    check(f.began==0 && f.ended==0,"inspect has no lifecycle side effects");
    check(adapter.execute(command).status==Status::Invoked,"timeline one-shot invokes complete pair");
    check(f.began==1 && f.ended==1 && !f.active && f.endedOwner==&f.owner,"native begin/reset paired on original owner");
    f.target.family=Adapter::Family::Viewer;
    check(adapter.execute(command).status==Status::Invoked && f.began==2 && f.ended==2,"viewer pair uses selected family");
    f.active=true;
    check(adapter.execute(command).status==Status::Unavailable && f.began==2 && f.ended==2 && f.active,
        "existing native scrub is preserved, never ended by mapper");
    f.active=false;f.rejection="native-pointer-surface-unavailable";
    check(adapter.execute(command).reason==f.rejection && f.began==2,"ineligible native context does not fall back");
    f.rejection.clear();f.verified=false;
    check(adapter.execute(command).reason=="native-command-image-unverified" && f.began==2,"wrong image never enters native");
    f.verified=true;f.target.owner.clear();
    check(adapter.inspect(command).status==Status::Disabled,"saving while customization owns focus retains verified capability");
    check(adapter.execute(command).reason=="native-pointer-focus-unsupported" && f.began==2,"unsupported focus never enters another surface");
    f.target.owner=&f.owner;
    check(adapter.inspect(command).status==Status::Supported,"same saved capability becomes ready when timeline focus returns");
    f.duringBegin=[&]{check(adapter.execute(command).reason=="native-command-reentrant","recursive command rejected");};
    check(adapter.execute(command).status==Status::Invoked && f.ended==3,"outer lifecycle completes after recursion rejection");
    f.duringBegin=[&]{f.target.owner=&f.other;};
    check(adapter.execute(command).status==Status::Invoked && f.endedOwner==&f.owner,"focus change during begin resets original owner");
    f.target.owner=&f.owner;f.duringBegin=[] {throw std::runtime_error("fixture");};
    check(adapter.execute(command).reason=="native-pointer-invocation-failed" && !f.active,"native exception still runs cleanup");
    f.duringBegin={};f.failCleanup=true;
    check(adapter.execute(command).reason=="native-pointer-cleanup-incomplete","unclosed native lifecycle is not reported invoked");
    f.failCleanup=false;f.active=false;
    auto ephemeral=new QObject;f.target.owner=ephemeral;f.duringBegin=[&]{delete ephemeral;};
    const int oldEnded=f.ended;
    check(adapter.execute(command).reason=="native-pointer-target-destroyed" && f.ended==oldEnded,
        "destroyed QObject never receives stale cleanup");
    f.active=false;f.duringBegin={};f.target.owner=&f.owner;
    auto heap=new Adapter(f.port());f.duringBegin=[&]{delete heap;heap=nullptr;};
    check(heap->execute(command).status==Status::Invoked && !heap && !f.active,
        "coordinator destruction during native call retains independent cleanup port");
    f.duringBegin={};
    auto duringEligibility=f.port();Adapter *eligibilityAdapter=nullptr;
    duringEligibility.eligible=[&](const Adapter::Target &){delete eligibilityAdapter;eligibilityAdapter=nullptr;return QString();};
    eligibilityAdapter=new Adapter(duringEligibility);
    check(eligibilityAdapter->execute(command).status==Status::Invoked && !eligibilityAdapter && !f.active,
        "eligibility callback can dispose dispatcher without losing copied lifecycle dependencies");
    auto disappearing=new QObject;f.target.owner=disappearing;auto deletingIdle=f.port();int idleChecks=0;
    deletingIdle.idle=[&](const Adapter::Target &){if(++idleChecks==2)delete disappearing;return true;};
    Adapter idleDeletion(deletingIdle);const int beforeDeletion=f.began;
    check(idleDeletion.execute(command).reason=="native-pointer-target-changed" && f.began==beforeDeletion,
        "owner destroyed by final idle check never reaches native begin");
    f.target.owner=&f.owner;
    auto changing=f.port();int selected=0;
    changing.select=[&]{auto value=f.target;if(++selected>1)value.owner=&f.other;return value;};
    Adapter unstable(changing);const int oldBegan=f.began;
    check(unstable.execute(command).reason=="native-pointer-target-changed" && f.began==oldBegan,
        "selection is revalidated before entering native");
    auto incomplete=f.port();incomplete.end={};Adapter missingEnd(incomplete);
    check(missingEnd.execute(command).reason=="native-pointer-adapter-unavailable","begin without cleanup adapter is rejected");
    std::thread worker([&]{check(adapter.execute(command).reason=="native-command-requires-gui-thread","wrong thread cannot enter native");});
    worker.join();
    check(adapter.execute(other).status==Status::Unsupported,"wrong context descriptor does not invoke application pointer path");
    std::printf("Native pointer command: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
