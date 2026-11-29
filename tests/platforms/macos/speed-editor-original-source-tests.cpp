// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>
#include <cstdio>
#include <stdexcept>
#include "../../../src/platforms/macos/speededitororiginalsource.h"
namespace {
using Source=Unbound::SpeedEditorOriginalSource;
using Routing=Unbound::SpeedEditorReportRouting;
namespace T=Unbound::MacSpeedEditorNativeTransport;
namespace N=Unbound::MacSpeedEditorNativeNodeOwnership;
namespace D=Unbound::MacSpeedEditorNativeTransportDispatch;
int checks=0,failures=0;
void check(bool value,const char *name){++checks;if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
void drain(){QElapsedTimer clock;clock.start();while(clock.elapsed()<18){QCoreApplication::processEvents();QThread::msleep(1);}}
struct Fixture {
    std::shared_ptr<std::atomic_bool> eligible=std::make_shared<std::atomic_bool>(true),lease=std::make_shared<std::atomic_bool>(true);
    Routing::AroundSetter around;Routing::SourceCompletion finished,cleanup;Source::Eligibility jobEligible;T::Handle handle=0;
    Source::Request request;int acquisitions=0,releases=0,setters=0,commits=0,cancels=0,completions=0;
    bool emitStop=true,emitNoAction=false,accept=true,held=true,deferCleanup=false,acceptCleanup=true,throwAfterScheduling=false;Source::Result completed;
    std::uint64_t generation=0;bool requiresHeld=false;
    alignas(8) std::array<unsigned char,0x2a0> owner{};
    alignas(8) std::array<std::uint64_t,3> node{};
    std::unique_ptr<Source> source;
    Fixture(){
        Unbound::MacSpeedEditorNativeModeIntent::publish(101,0x5000);
        request.input.device=101;request.input.token=3;request.input.epoch=7;request.input.logicalKey=47;
        request.input.pressSequence=8;request.eligible=eligible;
        Source::Api api;api.broker=&T::broker();
        api.acquire=[this]{++acquisitions;return Source::Result{true,{}};};api.release=[this]{++releases;};
        api.request=[this](const Source::Event &event,Source::Eligibility,bool held,T::Handle ticket,Routing::AroundSetter next,Routing::SourceCompletion done,Source::Eligibility job){
            generation=event.deviceGeneration;requiresHeld=held;handle=ticket;jobEligible=std::move(job);
            if(!accept)return Routing::SourceResult{false,"fixture-scheduling-failed"};
            around=std::move(next);finished=std::move(done);
            if(throwAfterScheduling)throw std::runtime_error("fixture scheduling throw");
            return Routing::SourceResult{true,""};
        };
        api.commit=[this](const Source::Event &event,const Source::Eligibility &eligible,bool held,T::Handle ticket){
            check(event.deviceGeneration==generation && ticket==handle && held==requiresHeld,"commit retains exact source generation and hold requirement");
            if(!eligible->load() || !lease->load() || (held && !this->held))return Routing::SourceResult{false,"fixture-source-retired"};
            ++commits;return Routing::SourceResult{true,""};
        };
        api.cancel=[this](std::uint64_t gen,T::Handle ticket,Routing::SourceCompletion completed){
            check(gen==generation && ticket==handle,"cancel targets exact provisional source token");++cancels;lease->store(false);
            if(!acceptCleanup)return Routing::SourceResult{false,"fixture-cleanup-scheduling-unavailable"};
            if(deferCleanup)cleanup=std::move(completed);else completed({true,""});
            return Routing::SourceResult{true,""};
        };
        source=std::make_unique<Source>(std::move(api));
    }
    ~Fixture(){source.reset();around={};finished={};drain();Unbound::MacSpeedEditorNativeModeIntent::retire(101);}
    bool prepare(){return source->prepare(request,[this](Source::Result result){++completions;completed=std::move(result);}).ok;}
    void hid(){
        if(jobEligible && !jobEligible->load()){finished({false,"native-source-job-retired"});around={};finished={};return;}
        Routing::Source physical{101,reinterpret_cast<void *>(0x5000),reinterpret_cast<IOHIDDeviceRef>(0x6000),[]{return true;}};
        const auto result=around(physical,[this]{
            ++setters;
            if(emitStop){
                const auto p=reinterpret_cast<std::uintptr_t>(owner.data());const auto n=reinterpret_cast<std::uintptr_t>(node.data());
                *reinterpret_cast<std::uintptr_t *>(owner.data()+0x288)=n;
                *reinterpret_cast<std::uint64_t *>(owner.data()+0x298)=1;
                node[1]=p+0x288;node[2]=605;
                N::Frame entry{};entry.arguments[0]=p;entry.arguments[1]=605;entry.preserved[0]=0x5000;entry.link=0x1009b22d0ULL;
                N::enqueued(entry);
                N::Frame leave{};leave.arguments[0]=p+0x158;leave.preserved[0]=p;leave.preserved[2]=605;leave.link=0x101486b58ULL;
                N::unlocking(leave);
            }
            if(emitNoAction) {
                const auto original=Unbound::MacSpeedEditorEvents::state().originalEnqueue.load();
                Unbound::MacSpeedEditorEvents::state().originalEnqueue=0x1014869f4ULL;
                N::Frame exit{};exit.link=0x1009b22d4ULL;exit.preserved[0]=0x5000;exit.preserved[1]=1;
                N::unlocking(exit,[](std::uintptr_t address,void *out,std::size_t size) {
                    if(address!=0x11d328220ULL || size!=sizeof(std::uintptr_t))return false;
                    const auto entry=reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorSharedEnqueueEntry);
                    std::memcpy(out,&entry,size);return true;
                });
                Unbound::MacSpeedEditorEvents::state().originalEnqueue=original;
            }
            return Routing::ModeResult{true,true,{},""};
        },lease,Unbound::MacSpeedEditorNativeModeIntent::capture(0x5000));
        finished({result.ok,result.reason});around={};finished={};
    }
    void native(bool posted=false){
        int selector=605,value=0;const auto h=T::broker().removed(reinterpret_cast<std::uintptr_t>(node.data()),reinterpret_cast<std::uintptr_t>(owner.data()),N::Removal::Pop,&selector,&value,true);
        if(!h){check(selector==0,"canceled source pop suppresses native effect");return;}
        if(posted)T::broker().posted(h,200,300);
        T::broker().consumerFinished(h,true);
    }
};
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);N::state().slide=0;D::install();
    {
        Fixture f;check(f.prepare(),"GUI preparation accepts immutable source request");
        check(!f.prepare(),"second pending preparation cannot overlap same physical generation");
        check(f.generation==101 && !f.requiresHeld,"tap retains actual physical source, not selected-device guess");
        f.hid();drain();check(!f.commits && !f.completions,"setter return alone cannot release original action");
        f.native();drain();check(f.commits==1 && f.completions==1 && f.completed.ok,"exact native completion commits mode before GUI completion");
        drain();check(f.completions==1,"completion is delivered exactly once");
    }
    {
        Fixture f;f.request.requiresHeld=true;f.prepare();f.hid();f.held=false;f.native();drain();
        check(!f.commits && f.completions==1 && !f.completed.ok && f.cancels,"released held source cannot commit after native receipt");
    }
    {
        Fixture f;f.prepare();f.eligible->store(false);f.hid();drain();
        check(!f.setters && !f.commits && f.completions==1 && !f.completed.ok,"preexecution cancellation has no native mode effect");
    }
    {
        Fixture f;f.prepare();f.hid();f.eligible->store(false);drain();f.native();drain();
        check(!f.commits && f.completions==1 && !f.completed.ok,"postsetter cancellation retires exact node and restores provisional mode");
    }
    {
        Fixture f;f.prepare();f.hid();f.native(true);drain();check(!f.completions,"real posted native event delays source completion");
        auto d=T::broker().dispatch(200,300);check(d.handle==f.handle && d.invoke,"actual native event retains source authorization");
        T::broker().dispatched(d.handle,true);drain();check(f.completed.ok && f.commits==1,"handler return, not enqueue, releases source preparation");
    }
    {
        Fixture f;f.emitStop=false;f.prepare();f.hid();drain();check(!f.commits && !f.completed.ok && f.completions==1,"missing native605 receipt is explicitly unavailable");
    }
    {
        Fixture f;f.emitStop=false;f.emitNoAction=true;f.prepare();f.hid();drain();
        check(f.commits==1 && f.completed.ok && f.completions==1,"explicit native gated NoAction receipt commits source without inventing a stop event");
    }
    {
        Fixture f;f.accept=false;check(!f.prepare(),"scheduling rejection is synchronous unavailable");
        check(!f.setters && !f.completions && !T::broker().pending(),"rejected request leaves no native effects or orphan correspondence");
    }
    {
        Fixture f;f.prepare();f.hid();f.source.reset();check(f.cancels>0 && !f.lease->load(),"owner destruction immediately retires provisional lease");
        check(!f.releases,"native slots remain leased while exact canceled node is pending");
        f.native();drain();check(f.releases==1 && !f.completions,"late native cleanup releases retained adapter without callback to destroyed owner");
    }
    {
        Fixture f;f.prepare();f.source.reset();drain();
        check(!f.setters && !f.releases && T::broker().pending(),"retired owner waits for queued-work retirement acknowledgment");
        f.around={};f.finished({false,"native-source-registration-retired"});f.finished={};drain();
        check(f.releases==1 && !T::broker().pending() && !f.completions,"scheduler retirement acknowledgment releases untouched source correspondence");
    }
    {
        Fixture f;f.prepare();f.source.reset();f.hid();drain();
        check(!f.setters && f.releases==1 && !f.completions,"late source callback cannot invoke setter after its coordinator retires");
    }
    {
        Fixture f;f.deferCleanup=true;f.prepare();f.hid();f.source.reset();f.native();drain();
        check(!T::broker().pending() && !f.releases,"native-node retirement alone cannot release pending mode cleanup");
        f.cleanup({true,""});f.cleanup={};drain();check(f.releases==1,"actual cleanup acknowledgment releases final retained leases");
    }
    {
        Fixture f;f.acceptCleanup=false;f.prepare();f.hid();f.eligible->store(false);f.native();drain();
        check(!f.completed.ok && f.source->failure()==QStringLiteral("fixture-cleanup-scheduling-unavailable"),"failed cleanup scheduling remains explicit unavailable status");
    }
    {
        Fixture f;f.throwAfterScheduling=true;check(!f.prepare(),"throwing scheduler rejects source preparation");drain();
        check(T::broker().pending(),"scheduler exception cannot fabricate callback retirement");
        f.hid();drain();check(!f.setters && !T::broker().pending() && !f.completions,"late callback after scheduling exception is retired before its setter");
    }
    check(!T::broker().pending(),"all source correspondence drains");
    std::printf("original native source: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
