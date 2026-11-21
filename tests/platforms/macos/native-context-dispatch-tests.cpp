// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/nativecontextdispatch.h"
#include <QApplication>
#include <array>
#include <thread>
#include <cstdio>

namespace {
using Dispatch=Unbound::MacNativeContextDispatch;
using Status=Dispatch::Status;
using Address=Dispatch::Address;
struct Fixture {
    struct NativeName {QString id,label;QList<int> scopes;};
    std::array<unsigned char,0xe0> manager{};
    std::array<unsigned char,24> holder{};
    std::array<unsigned char,0x78> timeline{},color{},duplicate{};
    QSet<Address> owners;
    QList<Address> before,after;
    QMap<int,NativeName> primary{{-1,{{},{},{}}},{7,{"EditTimeline","Edit Timeline",{}}},
        {20,{"ColorTimelinePanel","Color Timeline",{}}}};
    QMap<int,QPair<QString,quint64>> secondary;
    bool image=true,enabled=true,belongs=true,filterAllowed=true;
    int filters=0,invokes=0;
    Address invokedOwner=0;
    QString invokedId;
    std::function<void()> onFilter;
    Dispatch::Command command{"EditTimeline.savedAlias","viewZoomSubZoomOut",{"EditTimeline","Edit Timeline"},7,-1};
    template<class T> void put(unsigned char *at,T value) {std::memcpy(at,&value,sizeof(value));}
    static Address address(const void *value) {return reinterpret_cast<Address>(value);}
    Fixture() {
        for(auto item:{&timeline,&color,&duplicate}) {put(item->data(),Address(1));put(item->data()+0x28,(unsigned char)1);}
        put(timeline.data()+0x2c,7);put(color.data()+0x2c,20);put(duplicate.data()+0x2c,7);
        put(timeline.data()+0x70,Address(99));
        owners={address(timeline.data()),address(color.data())};
        holder[0]=1;put(holder.data()+8,address(manager.data()));
        sync();
    }
    void sync() {
        std::memcpy(manager.data()+0x58,&owners,8);put(manager.data()+0x78,address(timeline.data()));
        for(auto item:{&timeline,&color,&duplicate}) {
            std::memcpy(item->data()+0x58,&before,8);std::memcpy(item->data()+0x60,&after,8);
        }
    }
    Unbound::MacNativeContextSnapshot::Reader reader() {
        return [this](Address at,void *target,std::size_t size) {
            if(at==0x11d2b2be0ULL && size==8) {const auto value=address(holder.data());std::memcpy(target,&value,8);return true;}
            if(at==0x11dead7e8ULL && size==8) {std::memcpy(target,&primary,8);return true;}
            if(at==0x11dead7e0ULL && size==8) {std::memcpy(target,&secondary,8);return true;}
            return Unbound::MacNativeImageVerification::copyMemory(at,target,size);
        };
    }
    Dispatch::Snapshot snapshot() {return Unbound::MacNativeContextSnapshot::capture(reader(),0);}
    Dispatch::Port port() {
        Dispatch::Port out;
        out.verified=[this]{return image;};out.capture=[this]{return snapshot();};
        out.unchanged=[this](const auto &snapshot){return Unbound::MacNativeContextSnapshot::unchanged(reader(),snapshot);};
        out.belongs=[this](Address){return belongs;};
        out.hasAction=[](Address,const QString &id){return id=="viewZoomSubZoomOut";};
        out.enabled=[this](Address,const QString &){return enabled;};
        out.filter=[this](Address filter,const QString &id,Address owner,Address active) {
            ++filters;
            if(filter!=99 || id!=command.nativeId || owner!=address(timeline.data()) || active!=owner)return false;
            if(onFilter)onFilter();return filterAllowed;
        };
        out.invoke=[this](Address owner,const QString &id){++invokes;invokedOwner=owner;invokedId=id;};
        return out;
    }
};
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);int failures=0,checks=0;
    const auto check=[&](bool value,const char *message){++checks;if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    {
        Fixture f;const auto captured=f.snapshot();
        check(captured.reason.isEmpty() && captured.connectors.size()==2 && captured.active==Fixture::address(f.timeline.data()),
            "snapshot copies real Qt QSet, QList, QMap and QString allocations with native ownership layout");
        f.put(f.manager.data()+0x78,Fixture::address(f.color.data()));
        check(!Unbound::MacNativeContextSnapshot::unchanged(f.reader(),captured),"native focus change invalidates captured context");
        f.holder[0]=0;check(!f.snapshot().reason.isEmpty(),"snapshot never constructs an absent native singleton");
    }
    {
        Fixture f;const auto read=f.reader();Address data=0;std::memcpy(&data,&f.owners,8);
        int reads=0;
        const auto corrupt=[&](Address at,void *target,std::size_t size) {
            ++reads;if(!read(at,target,size))return false;
            if(at==data && size==48) {const int count=1025;std::memcpy(static_cast<unsigned char *>(target)+20,&count,4);}
            return true;
        };
        check(!Unbound::MacNativeContextSnapshot::capture(corrupt,0).reason.isEmpty() && reads<10,
            "oversized connector registry is rejected before traversal");
        f.before.append(Address(99));f.sync();
        check(!f.snapshot().reason.isEmpty(),"unregistered linked context is rejected before calling native methods");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        check(dispatch.inspect(f.command).status==Status::Supported && f.filters==0 && f.invokes==0,
            "inspection resolves an exact contextual alias without invoking filters or commands");
        const auto context=dispatch.context();
        check(context.reason.isEmpty() && context.active.id=="EditTimeline" && context.active.label=="Edit Timeline",
            "public context snapshot exposes copied native identity and label without pointers");
        check(dispatch.execute(f.command).status==Status::Invoked && f.filters==1 && f.invokes==1 &&
            f.invokedOwner==Fixture::address(f.timeline.data()) && f.invokedId=="viewZoomSubZoomOut",
            "execution filters once and calls exact connector plus base identity once");
        f.enabled=false;
        check(dispatch.execute(f.command).status==Status::Disabled && f.invokes==1 && f.filters==1,
            "disabled contextual action never falls back to another panel or Application");
        f.enabled=true;f.filterAllowed=false;
        check(dispatch.execute(f.command).status==Status::Disabled && f.filters==2 && f.invokes==1,
            "rejected filter consumes request without trying an alternate owner");
        f.command.context.id="ColorTimelinePanel";
        check(dispatch.execute(f.command).status==Status::Unsupported,"numeric and named identity must agree");
    }
    {
        Fixture f;f.owners.insert(Fixture::address(f.duplicate.data()));
        f.before.append(Fixture::address(f.color.data()));f.after.append(Fixture::address(f.duplicate.data()));f.sync();
        Dispatch dispatch(f.port());const auto context=dispatch.context();
        check(context.priority==QStringList{"ColorTimelinePanel","EditTimeline"} && !context.fingerprint.isEmpty(),
            "native pre-contexts then current owner then post-contexts retain first occurrence priority");
        f.put(f.manager.data()+0x78,Fixture::address(f.duplicate.data()));
        check(dispatch.context().fingerprint!=context.fingerprint,"same named context different native owner changes fingerprint");
        f.belongs=false;check(!dispatch.context().reason.isEmpty(),"unverified membership invalidates context chain without fallback");
        f.belongs=true;f.put(f.duplicate.data()+0x28,(unsigned char)0);
        check(!dispatch.context().reason.isEmpty(),"inactive current native owner cannot supply an authoritative Application fallback");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        f.onFilter=[&]{f.put(f.manager.data()+0x78,Fixture::address(f.color.data()));};
        check(dispatch.execute(f.command).reason=="native-context-changed-during-filter" && f.invokes==0,
            "filter-triggered focus switch cancels exact invocation");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        f.onFilter=[&]{f.owners.remove(Fixture::address(f.timeline.data()));f.sync();};
        check(dispatch.execute(f.command).status==Status::Unavailable && f.invokes==0,
            "filter-triggered owner removal cannot invoke a retired connector");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        f.onFilter=[&]{f.enabled=false;};
        check(dispatch.execute(f.command).status==Status::Disabled && f.invokes==0,
            "enabled state is checked again after native filter");
    }
    {
        Fixture f;Dispatch dispatch(f.port());Status recursive=Status::Invoked;
        f.onFilter=[&]{recursive=dispatch.execute(f.command).status;};
        check(dispatch.execute(f.command).status==Status::Invoked && recursive==Status::Unavailable && f.invokes==1,
            "filter reentrancy cannot invoke twice");
    }
    {
        Fixture f;auto dispatch=std::make_unique<Dispatch>(f.port());
        f.onFilter=[&]{dispatch.reset();};
        const auto result=dispatch->execute(f.command);
        check(!dispatch && result.status==Status::Invoked && f.invokes==1,"callback destruction retains independent dispatch state");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        f.owners.insert(Fixture::address(f.duplicate.data()));f.before.append(Fixture::address(f.duplicate.data()));f.sync();
        check(dispatch.execute(f.command).status==Status::Ambiguous && f.invokes==0,
            "two matching current-context owners are ambiguous rather than arbitrarily chosen");
        f.before.clear();f.sync();
        check(dispatch.execute(f.command).status==Status::Invoked,"registered but unrelated owner cannot steal contextual command");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        f.primary.insert(0x40000,{"EditPage","Edit Page",{}});
        f.secondary.insert(0x40000,{"EditPage",4});
        f.put(f.timeline.data()+0x2c,0x40000);
        f.command={"EditPage.zoomAlias","viewZoomSubZoomOut",{"EditPage","Edit Page"},0x40000,0x40000};
        check(dispatch.execute(f.command).status==Status::Invoked && f.invokes==1,
            "equal native page coordinates resolve the matching page connector");
    }
    {
        Fixture f;Dispatch dispatch(f.port());
        f.command.contextA=-1;
        check(dispatch.execute(f.command).status==Status::Unsupported,"descriptor without native numeric identity is unsupported");
        f.command.contextA=7;f.command.contextB=0x40000;
        check(dispatch.execute(f.command).status==Status::Unsupported,"unproven mixed native contexts remain explicit");
        f.command.contextB=-1;f.belongs=false;
        check(dispatch.execute(f.command).status==Status::Unavailable && f.invokes==0,"native membership veto is respected");
        f.belongs=true;f.image=false;
        check(dispatch.execute(f.command).status==Status::Unavailable,"unverified image cannot invoke private native ABI");
        Status worker=Status::Invoked;
        std::thread thread([&]{worker=dispatch.execute(f.command).status;});thread.join();
        check(worker==Status::Unavailable && f.invokes==0,"worker thread cannot dispatch native context commands");
    }
    std::printf("native context dispatch: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
