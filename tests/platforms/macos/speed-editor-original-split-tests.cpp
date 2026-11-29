// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include "speed-editor-whole-runtime/original-split-fixture.h"

using namespace OriginalSplitFixture;
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);int checks=0,failures=0;
    const auto check=[&](bool ok,const char *message) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    {
        const auto code=[] {return QString();};
        const auto continuous=[](const QString &) {return true;};
        for(const auto &gesture:{"press","hold","hold_left","hold_right"})
            check(!Split::resolve("split",gesture,code,continuous).supported(),
                "GUI adapter availability cannot admit the missing original physical source protocol");
        for(const auto &gesture:{"press","hold","hold_left","hold_right"}) {
            const auto outcome=Split::resolve("split",gesture,code,continuous,[]{return true;});
            check(outcome.supported() && outcome.sourceProtocol,
                "admitted effectful original outcome truthfully requires source protocol");
        }
        check(!Split::resolve("split","double_press",code,continuous,[]{return true;}).sourceProtocol,
            "Native NoAction double does not schedule source effects");
        check(Split::resolve("split","double_press",code,continuous).kind==
            Unbound::SpeedEditorOriginalCommands::Kind::NoAction,
            "native absence of a distinct double remains available without physical outcome effects");
    }
    {
        Fixture f;Split::Command command(f.api());
        check(command.execute().ok && f.downs==1 && f.ups==1 && f.effects==1 && f.cancels==0,
            "resolved native single invokes one synchronous target-dependent action");
        check(command.execute().ok && f.effects==2,"consecutive singles remain distinct actions");
    }
    {
        Fixture f;f.value.detector.clear();Split::Command command(f.api());
        check(command.execute().ok && f.effects==1,"native family may initialize its own absent detector");
    }
    for(int flags:{0,3,7}) {
        Fixture f;f.value.flags=flags;Split::Command command(f.api());
        check(!command.execute().ok && !f.downs,"other native detector policies cannot be reused as settled Split");
    }
    for(int state:{0,2,3,4,5}) {
        Fixture f;f.value.state=state;Split::Command command(f.api());
        check(!command.execute().ok && !f.downs,"existing native gesture state is not stolen");
    }
    {
        Fixture f;f.value.timer=8;Split::Command command(f.api());
        check(!command.execute().ok && !f.downs && !f.cancels,"existing native timer remains untouched");
        f.value.timer=0;f.value.gate=false;
        check(!command.execute().ok && !f.downs,"immediate-native-action gate cannot leak first down");
        f.value.gate=true;f.value.idle=false;
        check(!command.execute().ok && !f.downs,"existing native operation is preserved");
        f.value.idle=true;f.value.valid=false;
        check(!command.execute().ok && !f.downs,"missing target is rejected before native action");
        f.value.valid=true;f.admission="wrong-image";
        check(command.execute().reason=="wrong-image" && !f.downs,"image gate is authoritative");
    }
    for(int change=0;change<4;++change) {
        Fixture f;Split::Command command(f.api());
        f.duringDown=[&] {
            if(change==0)f.value.page=17;
            if(change==1)f.value.target=9;
            if(change==2)f.value.valid=false;
            if(change==3)throw std::runtime_error("begin interrupted");
        };
        check(command.execute().reason=="native-split-interrupted" && f.downs==1 && f.ups==0 &&
            f.effects==0 && f.cancels==1 && f.value.timer==0,
            "interrupted resolved action cancels exact detector without producing a split");
    }
    {
        Fixture f;Split::Command command(f.api());
        f.duringDown=[&]{f.value.target=9;};f.failCancel=true;
        check(command.execute().reason=="native-split-cancel-incomplete" && !f.effects,
            "native cancellation failure is explicit");
    }
    {
        Fixture f;Split::Command command(f.api());
        f.duringDown=[&]{check(command.execute().reason=="native-split-reentrant","recursive native action rejected");};
        check(command.execute().ok && f.effects==1,"outer action remains exactly once after rejected recursion");
    }
    {
        Fixture f;auto heap=new Split::Command(f.api());f.duringUp=[&]{delete heap;heap=nullptr;};
        check(heap->execute().ok && !heap && f.effects==1,"runtime disposal during native action retains copied dependencies");
    }
    {
        Fixture f;auto owner=new QObject;f.value.owner=owner;f.value.detector=new QObject(owner);Split::Command command(f.api());
        f.duringDown=[&]{delete owner;};
        check(command.execute().reason=="native-split-owner-retired" && !f.ups && !f.cancels,
            "destroyed owner never receives release or stale cancellation");
    }
    {
        Fixture f;Split::Command command(f.api());f.duringDown=[&]{f.detached=f.value;f.value.detector=&f.other;};
        check(command.execute().reason=="native-split-detector-changed" && !f.ups && f.cancels==1 &&
            f.detached.timer==0 && f.value.timer==12,
            "replacement detector is untouched while retained original timer is canceled");
    }
    {
        Fixture f;Split::Command command(f.api());f.failUp=true;
        check(command.execute().reason=="native-split-incomplete" && f.cancels==1 && !f.effects,
            "unsettled native release cancels rather than leaving a later hold");
    }
    {
        Fixture f;Split::Command command(f.api());f.duringUp=[] {throw std::runtime_error("effect exception");};
        check(command.execute().reason=="native-split-invocation-failed" && f.effects==1 && !f.cancels,
            "exception after native action is not retried or misreported successful");
    }
    {
        Fixture f;Split::Command command(f.api());std::thread worker([&]{
            check(command.execute().reason=="native-split-requires-gui-thread","wrong thread cannot enter native action");
        });worker.join();check(!f.downs,"wrong thread has no native effect");
    }
    {
        Fixture f;auto api=f.api();api.cancel={};Split::Command command(api);
        check(command.execute().reason=="native-split-adapter-unavailable" && !f.downs,
            "a command without cancellation cannot begin");
    }
    std::printf("Original native SPLIT: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
