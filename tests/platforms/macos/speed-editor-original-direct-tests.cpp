// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include "../../../src/platforms/macos/speededitororiginaldirect.h"

namespace Direct=Unbound::MacSpeedEditorOriginalDirect;
using Command=Unbound::NativeCommandIdentity::Command;
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);int checks=0,failures=0;
    const auto check=[&](bool ok,const char *message) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    QObject owner;QPointer<QObject> target=&owner;QString admission;
    int calls=0;QString invoked;std::function<void()> during;
    Direct::Api api{[&]{return admission;},[&]{return target;},[&](const Direct::Body &entry,QObject *actual) {
        check(actual==target.data(),"original action receives the guarded native owner");
        ++calls;invoked=entry.key;if(during)during();
    }};
    Direct::Command executor(api);
    const auto code=[] {return QString();};const auto source=[](const QString &){return true;};
    for(const auto &entry:Direct::bodies) {
        for(const auto &gesture:{"press","double_press","hold","hold_left","hold_right"})
            check(!Direct::resolve(entry.key,gesture,code).supported(),
                "native body alone does not establish source remap and physical gate policy");
        const auto press=Direct::resolve(entry.key,"press",code,source);
        const auto hold=Direct::resolve(entry.key,"hold",code,source);
        check(press.supported() && press.command.id==hold.command.id && !press.sourceProtocol,
            "direct family long press retains its original single without original-Jog effects");
        check(Direct::resolve(entry.key,"double_press",code,source).kind==Unbound::SpeedEditorOriginalCommands::Kind::NoAction,
            "canonical direct family has no separate native double action");
        check(!Direct::resolve(entry.key,"hold_left",code,source).supported() &&
              !Direct::resolve(entry.key,"hold_right",code,source).supported(),
            "GUI body cannot falsely admit native physical wheel behavior");
        const auto before=calls;
        check(executor.execute(press.command).ok && calls==before+1 && invoked==entry.key,
            "resolved original command dispatches precisely its native family body once");
        Unbound::SpeedEditorNativeSource physical{entry.rawKey,true,true};
        check(Direct::resolve(entry.key,"press",code,source,&physical).command.id==press.command.id,
            "actual native source resolves the admitted canonical physical family");
        physical.entered=false;
        check(Direct::resolve(entry.key,"hold",code,source,&physical).kind==Unbound::SpeedEditorOriginalCommands::Kind::NoAction,
            "native-suppressed source cannot execute the original body after deferred recognition");
        physical.valid=false;
        check(!Direct::resolve(entry.key,"press",code,source,&physical).supported(),
            "unobserved source does not invent a native outcome");
        physical={67,true,true};
        check(!Direct::resolve(entry.key,"press",code,source,&physical).supported(),
            "native remap to an unresolved family never falls back to the physical key body");
    }
    const Command command{Direct::commandId(Direct::bodies.front()),{}, {}};
    const auto before=calls;
    check(!executor.execute({"speed-editor.native.cut",{}, {}}).ok && calls==before,
        "catalog aliases cannot impersonate an original physical command");
    auto contextual=command;contextual.context.id="EditInspector";
    check(!executor.execute(contextual).ok && calls==before,"original action identity cannot carry a forged target context");
    admission="wrong-image";
    check(executor.execute(command).reason==admission && calls==before,"native code verification precedes execution");
    admission.clear();target.clear();
    check(executor.execute(command).reason=="native-direct-owner-unavailable" && calls==before,
        "uninitialized native owner never triggers a lazy resolver or action");
    target=&owner;
    during=[&] {check(executor.execute(command).reason=="native-direct-reentrant","native reentry cannot repeat the same physical action");};
    check(executor.execute(command).ok && calls==before+1,"outer native action remains once after reentry");
    during=[] {throw std::runtime_error("native effect interrupted");};
    check(executor.execute(command).reason=="native-direct-invocation-failed" && calls==before+2,
        "native exception is explicit and never retries an uncertain effect");
    during={};
    auto *heap=new Direct::Command(api);
    during=[&] {delete heap;heap=nullptr;};
    check(heap->execute(command).ok && !heap,"adapter disposal during native reentry preserves copied call dependencies");
    during={};
    auto *temporary=new QObject;target=temporary;
    during=[&] {delete temporary;};
    check(executor.execute(command).ok && target.isNull(),"native owner retirement after invocation never leads to a stale read or replay");
    during={};target=&owner;
    const auto previous=calls;
    std::thread worker([&] {check(executor.execute(command).reason=="native-direct-requires-gui-thread","native action cannot run on HID thread");});
    worker.join();check(calls==previous,"thread rejection has no native effect");
    auto missing=api;missing.invoke={};Direct::Command unavailable(missing);
    check(unavailable.execute(command).reason=="native-direct-adapter-unavailable" && calls==previous,
        "partial platform wiring cannot report an invoked original action");
    std::printf("Original direct native families: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}
