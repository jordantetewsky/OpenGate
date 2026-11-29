// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include "../../../src/platforms/macos/speededitornativetransportlease.h"
namespace {
namespace T=Unbound::MacSpeedEditorNativeTransport;
namespace D=Unbound::MacSpeedEditorNativeTransportDispatch;
namespace N=Unbound::MacSpeedEditorNativeNodeOwnership;
int checks=0,failures=0,effects=0,unlocks=0;std::uintptr_t nextNode=100;
void check(bool value,const char *name){++checks;if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
int nativeRead(void *event,std::uintptr_t) {
    auto *selector=reinterpret_cast<int *>(static_cast<char *>(event)+0x54);
    auto *value=reinterpret_cast<int *>(static_cast<char *>(event)+0x58);
    *selector=nextNode?605:0;*value=0;
    if(nextNode){D::removed(nextNode,10,N::Removal::Pop,selector,value);nextNode=0;}
    return *selector;
}
int nativeUnlock(void *,std::uintptr_t){++unlocks;return 17;}
void effect(QObject *,QEvent *){++effects;}
void throwingEffect(QObject *,QEvent *){++effects;throw std::runtime_error("fixture");}
struct Fixture {
    alignas(8) std::array<unsigned char,96> input{};
    alignas(8) std::array<unsigned char,32> posted{};
    std::shared_ptr<std::atomic_bool> eligible=std::make_shared<std::atomic_bool>(true);
    std::shared_ptr<std::atomic_bool> lease=std::make_shared<std::atomic_bool>(true);
    T::Handle handle=T::broker().reserve(eligible);std::uintptr_t link=0x102d061b4ULL;
    Fixture(){
        *reinterpret_cast<std::uintptr_t *>(input.data())=0x11d305ae0ULL;
        *reinterpret_cast<std::uintptr_t *>(posted.data())=0x11d3d5038ULL;
        *reinterpret_cast<std::uint16_t *>(posted.data()+0x10)=1000;
        *reinterpret_cast<int *>(posted.data()+0x14)=605;
        *reinterpret_cast<int *>(posted.data()+0x1c)=1;
        Unbound::MacSpeedEditorNativeModeIntent::publish(1,44);
        T::broker().bindLease(handle,lease,Unbound::MacSpeedEditorNativeModeIntent::capture(44),44);T::broker().queued(handle,10,100);nextNode=100;
        T::broker().modeFinished(handle,true,N::Emission::Queued);
    }
    ~Fixture(){Unbound::MacSpeedEditorNativeModeIntent::retire(1);}
    void read(){D::read(input.data(),link,nativeRead);}
    void post(){
        D::Frame frame{};frame.arguments[0]=200;frame.arguments[1]=reinterpret_cast<std::uintptr_t>(posted.data());
        frame.link=link==0x102d061b4ULL?0x102d077c0ULL:0x102d03074ULL;
        frame.frame=reinterpret_cast<std::uintptr_t>(input.data())+(link==0x102d061b4ULL?0xe8:0xb8);
        D::posted(frame);
    }
    void end(){if(link==0x102d061b4ULL)D::unlock(reinterpret_cast<void *>(0x11dd35660ULL),0x102d12470ULL,nativeUnlock);else read();}
    void dispatch(D::CustomEvent fn=effect){D::customEvent(reinterpret_cast<QObject *>(200),reinterpret_cast<QEvent *>(posted.data()),fn);}
    bool result(bool ok){const auto result=T::broker().take();return result.size()==1 && result.front().handle==handle && result.front().ok==ok;}
};
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);D::state().slide=0;
    check(D::install(),"production observer and consumer subscribers install together");
    for(bool secondary:{false,true}) {
        Fixture f;if(secondary)f.link=0x102d02f00ULL;f.read();
        check(T::broker().take().isEmpty(),"actual native reader does not complete source prematurely");
        f.post();f.end();check(T::broker().take().isEmpty(),"posted native event waits for real handler return");
        const auto before=effects;f.dispatch();check(effects==before+1 && f.result(true),"native handler completes once through production bridge");
        check(!T::broker().pending(),"successful dispatch releases exact correspondence");
    }
    {
        Fixture f;f.read();f.end();check(f.result(true),"primary direct/no-action native branch returns exact processing receipt");
    }
    {
        Fixture f;f.link=0x102d02f00ULL;f.read();f.end();check(f.result(false),"secondary consumer cannot invent a missing posted event");
    }
    {
        Fixture f;f.eligible->store(false);f.read();
        check(*reinterpret_cast<int *>(f.input.data()+0x54)==0,"retired source is stopped at owned pop before native branch effects");
        f.end();check(f.result(false) && !T::broker().pending(),"retired pop forwards cleanup without stale pending window");
    }
    for(bool nativeLease:{false,true}) {
        Fixture f;f.read();f.post();f.end();(nativeLease?f.lease:f.eligible)->store(false);
        const auto before=effects;f.dispatch();check(effects==before && f.result(false),"context or physical-mode retirement suppresses exact real Qt event");
    }
    {
        Fixture f;f.read();f.post();f.end();bool threw=false;
        try{f.dispatch(throwingEffect);}catch(...){threw=true;}
        check(threw && f.result(false),"native handler exception propagates while retiring source outcome");
    }
    {
        Fixture f;f.read();
        alignas(8) std::array<unsigned char,96> nested{};
        *reinterpret_cast<std::uintptr_t *>(nested.data())=0x11d305ae0ULL;
        D::read(nested.data(),0x102d02f00ULL,nativeRead);
        f.post();f.end();const auto before=effects;f.dispatch();
        check(effects==before && f.result(false),"nested consumer keeps outer event identity but retires its native effects");
    }
    {
        Fixture f;f.read();f.post();f.end();T::broker().eventDestroyed(reinterpret_cast<std::uintptr_t>(f.posted.data()));
        check(f.result(false),"undelivered native event destruction cannot release original action");
    }
    const auto before=effects;D::customEvent(reinterpret_cast<QObject *>(300),reinterpret_cast<QEvent *>(400),effect);
    check(effects==before+1,"unrelated native transport event forwards unchanged");
    check(unlocks>0 && !T::broker().pending(),"all owned correspondence is drained after native cleanup");
    std::printf("native transport dispatch: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
