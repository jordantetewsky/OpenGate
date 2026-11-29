// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include "../../../src/platforms/macos/speededitornativetransport.h"
namespace {
namespace T=Unbound::MacSpeedEditorNativeTransport;
namespace N=Unbound::MacSpeedEditorNativeNodeOwnership;
int checks=0,failures=0;
void check(bool value,const char *name){++checks;if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
struct Fixture {
    T::Broker broker;std::shared_ptr<std::atomic_bool> eligible=std::make_shared<std::atomic_bool>(true);
    std::shared_ptr<std::atomic_bool> lease=std::make_shared<std::atomic_bool>(true);
    T::Handle handle=broker.reserve(eligible);
    Fixture(){Unbound::MacSpeedEditorNativeModeIntent::publish(1,44);
        check(broker.bindLease(handle,lease,Unbound::MacSpeedEditorNativeModeIntent::capture(44),44),"lease projection binds before native setter");}
    ~Fixture(){Unbound::MacSpeedEditorNativeModeIntent::retire(1);}
    void queued(std::uintptr_t node=100){broker.queued(handle,10,node);}
    void mode(){broker.modeFinished(handle,true,N::Emission::Queued);}
    T::Handle pop(std::uintptr_t node=100,bool admitted=true) {
        int selector=605,value=0;const auto result=broker.removed(node,10,N::Removal::Pop,&selector,&value,admitted);
        check(selector==(result?605:0),"owned pop retains only a current admitted native stop");return result;
    }
};
void lifecycle() {
    {
        Fixture f;f.queued();f.mode();check(f.broker.take().isEmpty(),"enqueue alone does not complete stop");
        check(f.pop()==f.handle,"pop correlates exact node");
        check(f.broker.take().isEmpty(),"consumption begins without guessing effect completion");
        f.broker.consumerFinished(f.handle,true);
        const auto result=f.broker.take();check(result.size()==1 && result[0].ok,"synchronous native branch completes at its actual consumer end");
        check(f.broker.take().isEmpty() && !f.broker.pending(),"completion is delivered once");
    }
    {
        Fixture f;f.queued();check(f.pop()==f.handle,"native stop may finish before HID setter returns");
        check(f.broker.posted(f.handle,200,300),"real posted event binds to consumed node");
        f.broker.consumerFinished(f.handle,true);f.mode();
        check(f.broker.take().isEmpty(),"posted event is not complete at consumer return");
        const auto dispatch=f.broker.dispatch(200,300);check(dispatch.invoke && dispatch.handle==f.handle,"exact event is admitted");
        f.broker.dispatched(f.handle,true);const auto result=f.broker.take();
        check(result.size()==1 && result[0].ok,"actual handler return completes stop");
        f.broker.eventDestroyed(300);check(!f.broker.pending(),"normal event destruction cannot duplicate completion");
    }
    {
        Fixture f;f.queued();f.pop();f.broker.consumerFinished(f.handle,true);
        check(f.broker.take().isEmpty(),"native effect alone cannot precede hardware setter result");
        f.mode();check(f.broker.take().front().ok,"both native and source completion are required");
    }
    {
        Fixture f;f.broker.modeFinished(f.handle,true,N::Emission::None);
        const auto result=f.broker.take();check(result.size()==1 && !result[0].ok,"missing605 is unavailable, never guessed NoAction");
    }
}
void cancellation() {
    for(bool afterPost:{false,true}) {
        Fixture f;f.queued();f.mode();
        if(afterPost){f.pop();f.broker.posted(f.handle,200,300);f.broker.consumerFinished(f.handle,true);}
        Unbound::MacSpeedEditorNativeFrame::Frame nativeIntent{};
        nativeIntent.link=Unbound::MacSpeedEditorNativeMutexLease::state().slide.load()+0x1009b22d4ULL;
        nativeIntent.preserved[0]=44;nativeIntent.preserved[1]=3;
        Unbound::MacSpeedEditorNativeModeIntent::observe(nativeIntent);
        check(f.eligible->load() && f.lease->load(),"native intent retirement does not mutate core or wheel lease ownership");
        if(afterPost){check(!f.broker.dispatch(200,300).invoke,"new native mode intent suppresses exact posted source event immediately");f.broker.dispatched(f.handle,false);}
        else check(!f.pop(),"new native mode intent suppresses own605 before wheel reconcile");
        const auto result=f.broker.take();check(result.size()==1 && !result.front().ok && !f.broker.pending(),"superseded native source retires without original action");
    }
    for(bool nativeLease:{false,true}) {
        Fixture f;f.queued();f.mode();(nativeLease?f.lease:f.eligible)->store(false);
        check(!f.pop(),"retired source cannot enter any605 consumer branch");
        const auto result=f.broker.take();check(result.size()==1 && !result[0].ok && !f.broker.pending(),"retired own pop completes failure without stranded metadata");
    }
    {
        Fixture f;f.queued();f.mode();f.pop();f.broker.posted(f.handle,200,300);f.broker.consumerFinished(f.handle,true);
        f.eligible->store(false);const auto dispatch=f.broker.dispatch(200,300);
        check(!dispatch.invoke && dispatch.handle==f.handle,"context change between queue and Qt delivery suppresses exact stop event");
        f.broker.dispatched(f.handle,false);check(!f.broker.take().front().ok,"retired event cannot release original gesture");
    }
    {
        Fixture f;f.queued();f.mode();f.pop();f.broker.posted(f.handle,200,300);f.broker.consumerFinished(f.handle,true);
        check(f.broker.dispatch(200,300).invoke,"current native handler begins");
        f.eligible->store(false);f.broker.dispatched(f.handle,true);
        check(!f.broker.take().front().ok,"context reentrancy inside native handler retires original action");
    }
    {
        Fixture f;f.queued();f.mode();f.pop();f.broker.consumerFinished(f.handle,false);
        check(!f.broker.take().front().ok,"unproven or nested consumer end cannot claim synchronous success");
    }
    {
        Fixture f;f.queued();f.mode();check(!f.pop(100,false),"unknown consumer receives native empty result");
        check(!f.broker.take().front().ok,"unverified consumer retires source");
    }
}
void identity() {
    {
        Fixture f;f.queued();f.mode();int selector=605,value=0;
        check(!f.broker.removed(101,10,N::Removal::Pop,&selector,&value,true) && selector==605,"unrelated605 is untouched and cannot complete source");
        check(f.broker.take().isEmpty(),"unrelated pop is not borrowed as completion");
        f.broker.removed(100,10,N::Removal::Evicted,nullptr,nullptr,false);
        check(!f.broker.take().front().ok,"actual node eviction retires exact source");
    }
    {
        Fixture f;f.queued();f.mode();f.pop();f.broker.posted(f.handle,200,300);f.broker.consumerFinished(f.handle,true);
        f.broker.eventDestroyed(300);check(!f.broker.take().front().ok && !f.broker.pending(),"undelivered Qt event is retired before pointer reuse");
        check(f.broker.dispatch(200,300).invoke,"subsequent unrelated event at reused address passes through");
    }
    {
        Fixture f;f.queued();f.mode();f.pop();f.broker.posted(f.handle,200,300);f.broker.consumerFinished(f.handle,true);
        f.broker.ownerDestroyed(10);check(!f.broker.dispatch(200,300).invoke,"native queue owner destruction retires already posted event");
        f.broker.eventDestroyed(300);check(!f.broker.take().front().ok,"owner teardown cannot produce original action");
    }
    {
        Fixture f;f.queued();f.broker.cancel(f.handle);check(!f.broker.take().front().ok && f.broker.pending(),"early cancellation retains queued node identity");
        f.mode();f.pop();check(!f.broker.pending(),"later own pop releases canceled correspondence");
    }
    {
        T::Broker broker;auto eligible=std::make_shared<std::atomic_bool>(true);QList<T::Handle> handles;
        for(int i=0;i<128;++i)handles.append(broker.reserve(eligible));
        check(!handles.contains(0) && !broker.reserve(eligible),"bounded correspondence rejects overflow before any native request");
        for(auto handle:handles)broker.modeFinished(handle,false,N::Emission::None);
        check(broker.take().size()==128 && !broker.pending(),"failed bounded reservations release all entries");
    }
}
T::Broker *observed=nullptr;
void queued(T::Handle ticket,std::uintptr_t owner,std::uintptr_t node) noexcept {observed->queued(ticket,owner,node);}
void failed(T::Handle ticket,const char *reason) noexcept {observed->cancel(ticket,reason);}
void removed(std::uintptr_t node,std::uintptr_t owner,N::Removal why,int *selector,int *value) noexcept {observed->removed(node,owner,why,selector,value,true);}
bool memory(std::uintptr_t address,void *out,std::size_t bytes){std::memcpy(out,reinterpret_cast<void *>(address),bytes);return true;}
void nativeBoundaries() {
    static const N::Observer observer{queued,failed,removed};check(N::installObserver(&observer),"native node observer installs once");
    N::state().slide=0;
    for(bool wrongSource:{false,true}) {
        Fixture f;observed=&f.broker;
        alignas(8) std::array<unsigned char,0x300> owner{};
        std::array<std::uint64_t,3> node{{0,reinterpret_cast<std::uintptr_t>(owner.data())+0x288,605}};
        const auto address=reinterpret_cast<std::uintptr_t>(owner.data()),tail=reinterpret_cast<std::uintptr_t>(node.data());
        const std::uint64_t count=1;std::memcpy(owner.data()+0x288,&tail,8);std::memcpy(owner.data()+0x298,&count,8);
        N::SourceScope scope(f.handle,400);check(bool(scope),"source scope binds actual native device");
        N::SourceScope nested(f.handle,400);check(!nested,"nested source request is rejected before native mode setter");
        N::Frame enqueue{};enqueue.link=0x1009b22d0;enqueue.preserved[0]=wrongSource?401:400;
        enqueue.arguments[0]=address;enqueue.arguments[1]=605;N::enqueued(enqueue);
        N::Frame unlock{};unlock.link=0x101486b58;unlock.arguments[0]=address+0x158;
        unlock.preserved[0]=address;unlock.preserved[2]=605;N::unlocking(unlock,memory);
        check(scope.emission()==(wrongSource?N::Emission::Failed:N::Emission::Queued),"lock-owned exact tail requires matching physical source provenance");
        f.broker.modeFinished(f.handle,!wrongSource,scope.emission());
        if(!wrongSource) {
            int selector=605,value=0;N::Frame pop{};pop.link=0x101486fa8;pop.arguments[0]=tail;
            pop.preserved[0]=address;pop.preserved[1]=reinterpret_cast<std::uintptr_t>(&value);pop.preserved[2]=reinterpret_cast<std::uintptr_t>(&selector);
            N::removing(pop);check(selector==605,"actual deletion frame preserves current native pop");
            f.broker.consumerFinished(f.handle,true);check(f.broker.take().front().ok,"native append/removal boundaries feed same production correspondence");
        } else check(!f.broker.take().front().ok,"unexpected source frame never silently becomes NoAction");
    }
    observed=nullptr;
}
bool verifiedForwarder=true;
bool forwarderRead(std::uintptr_t address,void *out,std::size_t size) {
    if(address!=0x11d328220ULL || size!=sizeof(std::uintptr_t))return false;
    const auto value=verifiedForwarder?reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorSharedEnqueueEntry):std::uintptr_t(123);
    std::memcpy(out,&value,size);return true;
}
void nativeNoAction() {
    const auto oldOriginal=Unbound::MacSpeedEditorEvents::state().originalEnqueue.load();
    Unbound::MacSpeedEditorEvents::state().originalEnqueue=0x1014869f4ULL;
    for(int scenario=0;scenario<6;++scenario) {
        Fixture f;observed=&f.broker;verifiedForwarder=scenario!=4;
        N::SourceScope scope(f.handle,44);N::Frame frame{};
        frame.link=0x1009b22d4ULL;frame.preserved[0]=scenario==2?45:44;frame.preserved[1]=scenario==3?2:1;
        if(scenario==5){N::Frame attempted{};attempted.link=0x1009b22d0ULL;attempted.arguments[0]=10;attempted.arguments[1]=605;attempted.preserved[0]=44;N::enqueued(attempted);}
        if(scenario!=1)N::unlocking(frame,forwarderRead);
        f.broker.modeFinished(f.handle,true,scope.emission(),scope.failure());
        const auto results=f.broker.take();
        check(results.size()==1 && results.front().ok==(scenario==0),"only guarded exact notify exit establishes explicit native NoAction");
        check(!f.broker.pending(),"NoAction or failed receipt leaves no phantom native queue node");
    }
    {
        Fixture f;f.queued();f.broker.modeFinished(f.handle,true,N::Emission::NativeNoAction);
        check(!f.broker.take().front().ok,"NoAction cannot erase an already correlated native queue action");
        f.pop();f.broker.take();
    }
    Unbound::MacSpeedEditorEvents::state().originalEnqueue=oldOriginal;observed=nullptr;
}
}
int main(int argc,char **argv){QCoreApplication app(argc,argv);lifecycle();cancellation();identity();nativeBoundaries();nativeNoAction();
    std::printf("native transport correspondence: %d checks, %d failures\n",checks,failures);return failures?1:0;}
