// SPDX-License-Identifier: MIT
#pragma once
#include <map>
#include <vector>

namespace {
// Native object memory and deferred loop execution only; the production adapter
// supplies admission, tree traversal, deduplication and cancellation.
struct SpeedEditorAdoptionFixture {
    using Adoption=Unbound::SpeedEditorNativeAdoption;
    using Address=Adoption::Address;
    Address slide,device,loop=0x1230,currentLoop=0;
    std::array<unsigned char,0x118> manager{};
    std::array<unsigned char,0x20> holder{};
    std::array<unsigned char,0x30> node{};
    std::map<Address,Address> words;
    std::vector<std::function<void()>> tasks;
    bool enabled=true,verified=true,wrapped=false,managerLocked=false,deviceLocked=false,lockingCorrect=true;
    unsigned calls=0,locks=0,unlocks=0;
    std::function<void()> onRegister;
    template<class T> static void set(Address at,T value){std::memcpy(reinterpret_cast<void *>(at),&value,sizeof(value));}
    Address owner() const{return Address(manager.data());}
    explicit SpeedEditorAdoptionFixture(Address slide,Address device):slide(slide),device(device) {
        words[slide+0x11d2b2db0ULL]=Address(holder.data());
        set(Address(holder.data()),static_cast<unsigned char>(1));set(Address(holder.data())+8,owner());
        set(owner(),slide+0x11d2e9608ULL);set(owner()+0x38,slide+0x11d2b88b0ULL);
        words[slide+0x11d2b88c8ULL]=slide+0x1001081b8ULL;words[slide+0x11d2b88d0ULL]=slide+0x1001081ecULL;
        set(owner()+0xa8,loop);set(owner()+0x90,Address(node.data()));set(owner()+0x98,std::uint64_t(1));
        set(Address(node.data())+0x20,Address(0x12345678));set(Address(node.data())+0x28,device);
        set(device,slide+0x11d2e94e8ULL);set(device+0x30,slide+0x11d2b9b40ULL);
        words[slide+0x11d2e9530ULL]=slide+0x1009afb5cULL;
        words[slide+0x11d2b9b58ULL]=slide+0x1001081b8ULL;words[slide+0x11d2b9b60ULL]=slide+0x1001081ecULL;
        set(device+0x318,Address(0x12345678));set(device+0x288,static_cast<unsigned char>(0));
        set(device+0x2dc,std::uint32_t(0x1edb));set(device+0x2e0,std::uint32_t(0xda0e));
        set(device+0x88,std::uint64_t(0));set(device+0xa0,0);set(device+0x90,3);
    }
    Adoption::Port port() {
        Adoption::Port p;
        p.read=[this](Address a,void *target,std::size_t size) {
            const auto found=words.find(a);
            if(found!=words.end() && size==sizeof(Address)){std::memcpy(target,&found->second,size);return true;}
            return Unbound::MacNativeImageVerification::copyMemory(a,target,size);
        };
        p.verified=[this]{return verified;};p.enabled=[this]{return enabled;};p.currentLoop=[this]{return currentLoop;};
        p.lock=[this](Address lock) {
            ++locks;
            if(lock==owner()+0x38){lockingCorrect=lockingCorrect&&!managerLocked;managerLocked=true;return true;}
            if(lock==device+0x30){lockingCorrect=lockingCorrect&&managerLocked&&!deviceLocked;deviceLocked=true;return true;}
            lockingCorrect=false;return false;
        };
        p.unlock=[this](Address lock) {++unlocks;if(lock==owner()+0x38)managerLocked=false;else if(lock==device+0x30)deviceLocked=false;else lockingCorrect=false;};
        p.schedule=[this](Address target,std::function<void()> task)->std::function<void()> {
            lockingCorrect=lockingCorrect&&managerLocked&&target==loop;tasks.push_back(std::move(task));return []{};
        };
        p.registered=[this](Address context,Address hid) {return context==device&&hid==0x12345678&&wrapped;};
        p.registerDevice=[this](Address context) {
            lockingCorrect=lockingCorrect&&context==device&&currentLoop==loop&&managerLocked&&!deviceLocked;
            ++calls;wrapped=true;if(onRegister)onRegister();
        };
        return p;
    }
    void run(bool correctLoop=true) {
        currentLoop=correctLoop?loop:0x9999;auto ready=std::move(tasks);tasks.clear();
        for(auto &task:ready)task();currentLoop=0;
    }
};
template<class Check,class Forward> void speedEditorAdoptionChecks(std::uintptr_t slide,std::uintptr_t device,const Check &check,Forward forward) {
    using Fixture=SpeedEditorAdoptionFixture;using Adoption=Fixture::Adoption;
    {
        unsigned executed=0;auto port=Adoption::nativePort(0,{},{});
        auto cancellation=port.schedule(Fixture::Address(CFRunLoopGetCurrent()),[&]{++executed;});
        check(bool(cancellation) && !executed,
            "native scheduler retains a deferred CF runloop source");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,true);
        check(executed==1,"native CF source runs once and removes its own source safely");
        auto lifetime=std::make_shared<int>(0);std::weak_ptr<int> weak=lifetime;
        auto cancelled=port.schedule(Fixture::Address(CFRunLoopGetCurrent()),[lifetime,&executed]{++executed;});lifetime.reset();
        cancelled();cancelled={};CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,true);
        check(executed==1 && weak.expired(),"cancelled CF source releases captured work without running it");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());f.onRegister=forward;
        check(adoption.request()&&f.calls==0&&f.tasks.size()==1,"existing connection adoption defers to native loop");
        check(adoption.request()&&f.tasks.size()==1,"pending adoption does not queue twice");
        f.run();int mode=0;std::memcpy(&mode,reinterpret_cast<void *>(device+0x90),sizeof(mode));
        check(f.calls==1&&f.lockingCorrect&&f.locks==f.unlocks&&mode==3,"native member called once on native loop under lifetime lock without resetting mode");
        adoption.request();f.run();check(f.calls==1,"already wrapped registration is not replaced");
        f.wrapped=false;adoption.request();f.run();check(f.calls==1,"later external replacement is not stolen on refresh");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());adoption.request();f.wrapped=true;f.run();
        check(f.calls==0,"native discovery winning the queue race prevents duplicate registration");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());adoption.request();adoption.cancel();f.run();
        check(f.calls==0,"last owner cancellation invalidates queued adoption");
        adoption.request();f.run();check(f.calls==1,"new ownership epoch can adopt after cancelled task");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());adoption.request();f.run(false);
        check(f.calls==0,"wrong execution loop never touches native registration");
        Fixture::set(device+0x288,static_cast<unsigned char>(1));adoption.request();f.run();check(f.calls==0,"closing native device cannot be adopted");
        Fixture::set(device+0x288,static_cast<unsigned char>(0));Fixture::set(device+0x88,std::uint64_t(1));
        adoption.request();f.run();check(f.calls==0,"native held press defers adoption until neutral");
        Fixture::set(device+0x88,std::uint64_t(0));adoption.request();f.run();check(f.calls==1,"neutral retry adopts without reconnect");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());adoption.request();Fixture::set(f.owner()+0xc0,static_cast<unsigned char>(1));f.run();
        check(f.calls==0,"manager shutdown after scheduling prevents adoption");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());adoption.request();Fixture::set(f.owner()+0x90,Fixture::Address(0));Fixture::set(f.owner()+0x98,std::uint64_t(0));f.run();
        check(f.calls==0,"device removed before handoff is never dereferenced or registered");
    }
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());f.verified=false;
        check(!adoption.request()&&f.tasks.empty(),"unsupported native code cannot schedule adoption");
    }
#if defined(__aarch64__)
    {
        Fixture f(slide,device);Adoption adoption(slide,f.port());
        f.words[slide+0x11d2b9b60ULL]=7;adoption.request();f.run();
        check(f.calls==0,"foreign device unlock replacement prevents adoption");
        auto &node=Unbound::MacSpeedEditorNativeMutexLease::state();
        const auto oldSlide=node.slide.load();const auto oldClients=node.clients.load();
        node.slide=slide;node.clients=1;
        f.words[slide+0x11d2b9b60ULL]=reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorQueueUnlock);
        adoption.request();f.run();
        check(f.calls==1,"existing-device adoption accepts exact owned queue unlock without changing manager lock guards");
        node.slide=oldSlide;node.clients=oldClients;
    }
#endif
}
}
