// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <CoreFoundation/CoreFoundation.h>
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

namespace Unbound {
// Re-registers existing native devices on their original HID loop, under the
// native tree's lifetime lock. Callback ownership remains with ReportLease.
class SpeedEditorNativeAdoption {
public:
    using Address=std::uintptr_t;
    struct Port {
        std::function<bool(Address,void *,std::size_t)> read;
        std::function<bool()> verified,enabled;
        std::function<bool(Address)> lock;
        std::function<void(Address)> unlock;
        std::function<Address()> currentLoop;
        // Must retain the loop and defer work; never invoke inline.
        std::function<std::function<void()>(Address,std::function<void()>)> schedule;
        std::function<bool(Address,Address)> registered;
        std::function<void(Address)> registerDevice;
    };
    SpeedEditorNativeAdoption(Address slide,Port port):state(std::make_shared<State>(slide,std::move(port))) {}
    ~SpeedEditorNativeAdoption(){cancel();}
    void cancel() {
        ++state->epoch;std::function<void()> cancelTask;
        {std::lock_guard<std::mutex> lock(state->queueMutex);state->pending=0;cancelTask.swap(state->cancelTask);}
        if(cancelTask)cancelTask();
    }
    bool request() {
        const auto s=state;const auto &p=s->port;
        if(!p.read || !p.verified || !p.enabled || !p.lock || !p.unlock || !p.currentLoop ||
           !p.schedule || !p.registered || !p.registerDevice || !p.enabled() || !p.verified())return false;
        const auto token=s->epoch.load();std::uint64_t empty=0;
        if(!s->pending.compare_exchange_strong(empty,token))return true;
        const auto manager=s->manager();
        if(!manager){s->finish(token);return false;}
        Lock lock(p,manager+0x38);
        Address loop=0;
        if(!lock.held || !s->liveManager(manager) || !s->read(manager+0xa8,loop) || !loop || !p.enabled() || s->epoch.load()!=token) {
            s->finish(token);return false;
        }
        // Only a retained CFRunLoop and our own state cross the handoff. Native
        // manager, tree nodes, HID and device pointers are selected again there.
        auto cancelTask=p.schedule(loop,[s,loop,token] {
            if(s->epoch.load()==token && s->port.enabled() && s->port.currentLoop()==loop)s->adopt(loop,token);
            s->finish(token);
        });
        const bool scheduled=bool(cancelTask);
        if(scheduled) {
            std::lock_guard<std::mutex> guard(s->queueMutex);
            if(s->pending.load()==token && s->epoch.load()==token)s->cancelTask.swap(cancelTask);
        } else s->finish(token);
        if(cancelTask){s->finish(token);cancelTask();} // Work completed/cancelled while scheduling.
        return scheduled;
    }
    static Port nativePort(Address slide,std::function<bool()> enabled,
                           std::function<bool(Address,Address)> registered) {
        Port p;p.read=MacNativeImageVerification::copyMemory;p.enabled=std::move(enabled);p.registered=std::move(registered);
        const auto verified=std::make_shared<std::atomic<int>>(-1);
        p.verified=[slide,verified] {if(verified->load()<0)verified->store(codeMatches(slide)?1:0);return verified->load()==1;};
        p.lock=[slide](Address lock) {return reinterpret_cast<bool (*)(void *,bool)>(slide+0x1001081b8ULL)(reinterpret_cast<void *>(lock),true);};
        p.unlock=[slide](Address lock) {reinterpret_cast<void (*)(void *)>(slide+0x1001081ecULL)(reinterpret_cast<void *>(lock));};
        p.currentLoop=[] {return Address(CFRunLoopGetCurrent());};
        p.registerDevice=[slide](Address device) {reinterpret_cast<bool (*)(void *)>(slide+0x1009afb5cULL)(reinterpret_cast<void *>(device));};
        p.schedule=[](Address address,std::function<void()> task)->std::function<void()> {
            struct Handle {
                CFRunLoopRef loop;CFRunLoopSourceRef source=nullptr;
                ~Handle(){if(source){CFRunLoopSourceInvalidate(source);CFRelease(source);}CFRelease(loop);}
            };
            struct Work {CFRunLoopSourceRef source=nullptr;std::function<void()> task;};
            const auto loop=reinterpret_cast<CFRunLoopRef>(address);
            CFRetain(loop);
            auto handle=std::make_shared<Handle>();handle->loop=loop;
            auto work=new Work{nullptr,std::move(task)};
            CFRunLoopSourceContext context{};context.info=work;
            context.release=[](const void *info){delete static_cast<const Work *>(info);};
            context.perform=[](void *info) {
                auto work=static_cast<Work *>(info);const auto source=work->source;
                CFRetain(source);CFRunLoopSourceInvalidate(source);
                work->task();CFRelease(source);
            };
            const auto source=CFRunLoopSourceCreate(kCFAllocatorDefault,0,&context);
            if(!source){delete work;return {};}
            work->source=source;handle->source=source;CFRunLoopAddSource(loop,source,kCFRunLoopDefaultMode);
            CFRunLoopSourceSignal(source);CFRunLoopWakeUp(loop);
            return [handle]{CFRunLoopSourceInvalidate(handle->source);};
        };
        return p;
    }
private:
    struct Lock {
        const Port &port;Address address;bool held;
        Lock(const Port &p,Address address):port(p),address(address),held(p.lock(address)) {}
        ~Lock(){if(held)port.unlock(address);}
    };
    struct Identity {Address manager,hid,device;};
    struct State {
        Address slide;Port port;std::atomic<std::uint64_t> epoch{1},pending{0};
        std::mutex mutex,queueMutex;std::function<void()> cancelTask;
        std::array<Identity,256> attempted{};std::size_t count=0;
        State(Address slide,Port port):slide(slide),port(std::move(port)) {}
        template<class T> bool read(Address a,T &v) const {return port.read(a,&v,sizeof(v));}
        void finish(std::uint64_t token){
            std::function<void()> completed;
            {std::lock_guard<std::mutex> lock(queueMutex);if(pending.compare_exchange_strong(token,0))completed.swap(cancelTask);}
            if(completed)completed();
        }
        Address manager() const {
            Address holder=0,value=0,vptr=0;unsigned char ready=0;
            if(!read(slide+0x11d2b2db0ULL,holder) || !holder || !read(holder,ready) || !(ready&1) ||
               !read(holder+8,value) || !value || !read(value,vptr) || vptr!=slide+0x11d2e9608ULL)return 0;
            Address lock=0,enter=0,leave=0;
            if(!read(value+0x38,lock) || lock!=slide+0x11d2b88b0ULL ||
               !read(lock+0x18,enter) || enter!=slide+0x1001081b8ULL ||
               !read(lock+0x20,leave) || leave!=slide+0x1001081ecULL)return 0;
            return value;
        }
        bool liveManager(Address value) const {
            unsigned char closing=1;return manager()==value && read(value+0xc0,closing) && !closing;
        }
        void adopt(Address expectedLoop,std::uint64_t token) {
            std::lock_guard<std::mutex> serial(mutex);
            const auto owner=manager();if(!owner)return;
            Lock lifetime(port,owner+0x38);Address loop=0,root=0;std::uint64_t size=0;
            if(!lifetime.held || !liveManager(owner) || !read(owner+0xa8,loop) || loop!=expectedLoop ||
               !read(owner+0x90,root) || !read(owner+0x98,size) || size>256)return;
            std::array<Address,256> pendingNodes{},seen{};std::array<Identity,256> candidates{};
            std::size_t pendingCount=0,visited=0;
            if(root)pendingNodes[pendingCount++]=root;
            while(pendingCount) {
                if(epoch.load()!=token || !port.enabled())return;
                const auto node=pendingNodes[--pendingCount];
                if(visited>=size || visited>=seen.size())return;
                for(std::size_t i=0;i<visited;++i)if(seen[i]==node)return;
                seen[visited++]=node;
                Address left=0,right=0,hid=0,device=0;
                if(!read(node,left) || !read(node+8,right) || !read(node+0x20,hid) || !read(node+0x28,device))return;
                for(auto child:{left,right})if(child){if(pendingCount==pendingNodes.size())return;pendingNodes[pendingCount++]=child;}
                candidates[visited-1]={owner,hid,device};
            }
            if(visited!=size)return;
            for(std::size_t candidate=0;candidate<visited;++candidate) {
                const auto hid=candidates[candidate].hid,device=candidates[candidate].device;
                if(epoch.load()!=token || !port.enabled())return;
                if(!hid || !device || port.registered(device,hid))continue;
                bool previous=false;
                for(std::size_t i=0;i<count;++i)if(attempted[i].manager==owner && attempted[i].hid==hid && attempted[i].device==device)previous=true;
                if(previous || count==attempted.size())continue;
                Address vptr=0,actualHid=0,member=0,deviceLock=0,enter=0,leave=0;std::uint32_t vendor=0,product=0;unsigned char closing=1;
                if(!read(device,vptr) || vptr!=slide+0x11d2e94e8ULL || !read(vptr+0x48,member) || member!=slide+0x1009afb5cULL ||
                   !read(device+0x318,actualHid) || actualHid!=hid || !read(device+0x288,closing) || closing ||
                   !read(device+0x2dc,vendor) || vendor!=0x1edb || !read(device+0x2e0,product) || product!=0xda0e ||
                   !read(device+0x30,deviceLock) || deviceLock!=slide+0x11d2b9b40ULL ||
                   !read(deviceLock+0x18,enter) || enter!=slide+0x1001081b8ULL ||
                   !read(deviceLock+0x20,leave) || leave!=slide+0x1001081ecULL)continue;
                // Start only at native neutral. The same loop cannot deliver a
                // new HID edge between this check and the registration call.
                {
                    Lock lock(port,device+0x30);std::uint64_t pressed=1;int held=1;
                    if(!lock.held || !read(device+0x88,pressed) || pressed || !read(device+0xa0,held) || held)continue;
                }
                if(epoch.load()!=token || !port.enabled() || port.registered(device,hid))continue;
                attempted[count++]={owner,hid,device};
                // This real native call reaches the existing broker through its
                // verified import caller. Never fabricate callback provenance.
                port.registerDevice(device);
            }
        }
    };
    std::shared_ptr<State> state;
    static bool codeMatches(Address slide) {
        struct Range {Address address;int size;const char *hash;};
        static const Range ranges[]{
            {0x1009afb5cULL,68,"7d2ddc759784574abf1432abd57067e566b715d44683cbc72bbeddfcd55d163a"},
            {0x1009b51b4ULL,424,"e3e52b7d8bb4f436ad736ae7ebb12a8067dc27235e1ac09f18ffed4be0d013cd"},
            {0x1009b65d0ULL,672,"4a563efb85a432073d347af68bb07d4b035e95feabb9a36a14bb1cf7bb1a3b8a"},
            {0x1009b6bbcULL,480,"9da96b91f180847d1e5e38a44a570738ae2776942e895e9628c82fc16bcaa5cb"},
            {0x1001081b8ULL,80,"c6af9cb4308e1a64d7ad29cf4dbd5bae8c599861c0249b0bb437f695d5bbb8d7"}};
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
}
