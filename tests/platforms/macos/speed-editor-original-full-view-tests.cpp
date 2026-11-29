// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <map>
#include <thread>
#include <stdexcept>
#include "../../../src/platforms/macos/speededitororiginalfullview.h"
namespace View=Unbound::MacSpeedEditorOriginalFullView;
using Native=Unbound::NativeCommandIdentity::Command;
struct Memory {
    std::map<std::uintptr_t,unsigned char> bytes;
    template<class T>void put(std::uintptr_t address,T value) {
        const auto *input=reinterpret_cast<const unsigned char *>(&value);
        for(std::size_t i=0;i<sizeof(value);++i)bytes[address+i]=input[i];
    }
    bool read(std::uintptr_t address,void *value,std::size_t size)const {
        auto *output=static_cast<unsigned char *>(value);
        for(std::size_t i=0;i<size;++i){const auto it=bytes.find(address+i);if(it==bytes.end())return false;output[i]=it->second;}return true;
    }
};
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);unsigned checks=0,failures=0;
    const auto check=[&](bool ok,const char *name){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    Memory memory;const auto pointer=[&](std::uintptr_t a,std::uintptr_t v){memory.put(a,v);};
    pointer(0x11df81660ULL,0x1000);pointer(0x1150,0x2000);pointer(0x2078,0x3000);pointer(0x2060,0x4000);
    pointer(0x30e0,0x5000);pointer(0x4098,0x6000);memory.put(0x5004,1);memory.put(0x6004,1);
    pointer(0x30e8,0x7000);pointer(0x40a0,0x8000);
    const View::Read read=[&](auto a,auto p,auto n){return memory.read(a,p,n);};
    auto state=View::readState(read,0,2);
    check(state.valid && state.fullscreen && state.edit==0x3000 && state.cut==0x4000,"Edit fullscreen uses exact native getter and control predicates");
    state=View::readState(read,0,17);check(state.valid && state.fullscreen,"Cut fullscreen uses its distinct native offsets");
    pointer(0x30e8,0);state=View::readState(read,0,2);check(state.valid && !state.fullscreen,"nonexistent native full view selects immediate policy");
    pointer(0x30e8,0x7000);memory.put(0x5004,0);check(!View::readState(read,0,2).fullscreen,"expired native control prevents fullscreen policy");
    memory.put(0x5004,1);pointer(0x30e0,0);check(View::readState(read,0,2).valid && !View::readState(read,0,2).fullscreen,"missing optional full-view control is native false, not an invalid page");
    pointer(0x30e0,0x5000);pointer(0x2078,0);check(!View::readState(read,0,2).valid,"missing active Edit target rejects native predicate without dereference");
    pointer(0x2078,0x3000);memory.bytes.erase(0x5004);check(!View::readState(read,0,2).valid,"unreadable native predicate remains unavailable instead of inferred false");
    memory.put(0x5004,1);check(View::readState(read,0,15).valid && !View::readState(read,0,15).fullscreen,"other native pages select flags1 without Edit or Cut dereference");
    check(!View::readState(read,0,-1).valid,"unknown native page cannot establish policy");
    state=View::readState(read,0,2);const auto available=[] {return QString();};const auto snapshot=[&]{return state;};const auto source=[] {return true;};
    for(const auto fullscreen:{false,true}) {
        state.fullscreen=fullscreen;
        const auto press=View::resolve("full_view","press",available,snapshot,source);
        check(press.supported() && press.policy && press.policy->flags==(fullscreen?3:1) && press.policy->deferSingle==fullscreen &&
            press.policy->refreshWhenIdle && press.policy->nativeFamily,"original FULL VIEW supplies dynamic native policy for shared recognizer");
        check(View::resolve("full_view","hold",available,snapshot,source).command.id==press.command.id,
            "native result3 uses same SinglePressed slot without invented hold fallback");
        check(View::resolve("full_view","double_press",available,snapshot,source).command.id==View::commandId(true),
            "already recognized native double retains its action despite current fullscreen state changes");
    }
    check(!View::resolve("full_view","press",available,snapshot).supported(),"GUI action proof alone cannot admit missing source physical policy");
    check(!View::resolve("full_view","hold_left",available,snapshot,source).supported(),"GUI action cannot impersonate physical held-wheel suppression");
    Unbound::SpeedEditorNativeSource physical{45,true,true};
    check(View::resolve("full_view","press",available,snapshot,source,&physical).supported(),"verified canonical native source resolves FULL VIEW");
    physical.logicalKey=47;check(!View::resolve("full_view","press",available,snapshot,source,&physical).supported(),"logical remap cannot silently execute physical FULL VIEW body");
    physical.entered=false;check(View::resolve("full_view","press",available,snapshot,source,&physical).kind==Unbound::SpeedEditorOriginalCommands::Kind::NoAction,"verified suppressed source preserves native no-action");
    physical.valid=false;check(!View::resolve("full_view","press",available,snapshot,source,&physical).supported(),"unobserved source is not a native no-action");
    unsigned calls=0;bool twice=false;QString admission;std::function<void()> during;
    View::Api api{[&]{return admission;},snapshot,[&](bool value){++calls;twice=value;if(during)during();}};
    View::Command command(api);const Native single{View::commandId(false),{},{}},doublePress{View::commandId(true),{},{}};
    check(command.execute(single).ok && calls==1 && !twice,"resolved original single invokes complete native slot once");
    check(command.execute(doublePress).ok && calls==2 && twice,"resolved original double invokes distinct complete native slot once");
    state.cut=0;check(command.execute(doublePress).reason=="native-full-view-cut-target-unavailable" && calls==2,"Edit double protects the Cut target used by native fallback branch");
    check(command.execute(single).ok && calls==3,"single remains available without unrelated Cut target");state.cut=0x4000;
    admission="wrong-image";check(command.execute(single).reason==admission && calls==3,"code guard precedes any native action");admission.clear();
    state.valid=false;check(!command.execute(single).ok && calls==3,"missing current native target prevents invocation");state.valid=true;
    auto forged=single;forged.context.id="EditInspector";check(!command.execute(forged).ok && calls==3,"original identity cannot forge mapping destination into native target");
    during=[&]{check(command.execute(single).reason=="native-full-view-reentrant","native reentry cannot duplicate an original outcome");};
    check(command.execute(single).ok && calls==4,"outer native invocation remains once after reentry");
    during=[] {throw std::runtime_error("interrupted native action");};check(command.execute(single).reason=="native-full-view-invocation-failed" && calls==5,"uncertain native effect is never retried");
    auto *temporary=new View::Command(api);during=[&]{delete temporary;temporary=nullptr;};check(temporary->execute(single).ok && !temporary,"adapter destruction during native callback preserves copied dependencies");during={};
    const auto before=calls;std::thread worker([&]{check(command.execute(single).reason=="native-full-view-requires-gui-thread","native action rejects HID-thread invocation");});worker.join();check(calls==before,"thread rejection has no native effects");
    std::printf("Original FULL VIEW: %u checks, %u failures\n",checks,failures);return failures?1:0;
}
