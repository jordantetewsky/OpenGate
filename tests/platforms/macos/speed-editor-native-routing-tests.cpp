// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/speededitornativerouting.h"
#include <QCoreApplication>
#include <cstring>
#include <cstdio>
#include <list>

namespace Unbound {
class SpeedEditorNativeRoutingTests {
    using R=SpeedEditorNativeRouting;
    struct QueueNode {std::uintptr_t prev=0,next=0;int selector=0,value=0;};
    inline static std::array<unsigned char,0x300> receiver{},device{},manager{};
    inline static std::list<QueueNode> nodes;
    inline static int calls=0,failures=0;
    inline static bool corruptNext=false;
    template<class T> static void put(unsigned char *at,T value) {std::memcpy(at,&value,sizeof(value));}
    static std::uintptr_t managerAddress() {return reinterpret_cast<std::uintptr_t>(manager.data());}
    static std::uintptr_t address() {return reinterpret_cast<std::uintptr_t>(receiver.data());}
    static void relink() {
        const auto sentinel=address()+0x288;
        auto older=sentinel;
        for(auto &node:nodes) {node.prev=older;if(older!=sentinel)reinterpret_cast<QueueNode *>(older)->next=reinterpret_cast<std::uintptr_t>(&node);older=reinterpret_cast<std::uintptr_t>(&node);}
        if(!nodes.empty())nodes.back().next=sentinel;
        put(receiver.data()+0x288,nodes.empty()?sentinel:reinterpret_cast<std::uintptr_t>(&nodes.back()));
        put(receiver.data()+0x290,nodes.empty()?sentinel:reinterpret_cast<std::uintptr_t>(&nodes.front()));
    }
    static void push(void *,int selector,int value,int coalesce) {
        ++calls;
        if(corruptNext) {value+=10;corruptNext=false;}
        if(selector==0x70010000 && (std::uint32_t(value)&0x70010200U)==0x70010200U)nodes.clear();
        if(std::count_if(nodes.begin(),nodes.end(),[&](const auto &n){return n.selector==selector;})>=6) {
            auto first=std::find_if(nodes.begin(),nodes.end(),[&](const auto &n){return n.selector==selector;});
            if(coalesce)value+=first->value;
            nodes.erase(first);
        }
        nodes.push_back({0,0,selector,value});relink();
    }
    static void pop(void *,int *selector,int *value) {
        if(nodes.empty()) {*selector=0;*value=0;return;}
        *selector=nodes.front().selector;*value=nodes.front().value;nodes.pop_front();relink();
    }
    static void check(bool value,const char *message) {if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}}
    static void reset() {
        auto &s=R::state();s.down.clear();s.ready.clear();s.tags={};s.mappings.clear();s.accepting=true;s.claimed=false;s.failure="";++s.epoch;
        s.slide=reinterpret_cast<std::uintptr_t>(&managerAddress)-0x1009b04f4ULL;
        s.originalEnqueue=reinterpret_cast<std::uintptr_t>(&push);s.originalDequeue=reinterpret_cast<std::uintptr_t>(&pop);
        receiver={};device={};manager={};nodes.clear();calls=0;corruptNext=false;
        put(receiver.data(),s.slide+0x11d3281d0ULL);put(manager.data()+0xa8,CFRunLoopGetCurrent());
        put(device.data(),s.slide+0x11d2e94e8ULL);put(device.data()+0x2dc,0x1edb);put(device.data()+0x2e0,0xda0e);relink();
    }
    static void edge(int key,bool press) {
        MacSpeedEditorEvents::Frame f{};auto &s=R::state();
        f.arguments[0]=address();f.arguments[1]=307+key;f.arguments[2]=press?1:0;
        f.preserved[press?0:1]=reinterpret_cast<std::uintptr_t>(device.data());f.preserved[2]=key;f.preserved[3]=307+key;
        f.link=s.slide+(press?0x1009b399cULL:0x1009b0e48ULL);R::enqueue(f);
    }
    static void drain(int &selector,int &value) {R::dequeue(receiver.data(),&selector,&value,R::state().slide+0x1010cbfbcULL);}
public:
    static int run() {
        R routing;int selector=0,value=0;
        reset();routing.publish({});
        auto &observer=MacSpeedEditorEvents::state();observer.slide=R::state().slide;observer.capture.arm();
        edge(4,true);edge(4,false);
        check(observer.next==2 && observer.entries[0].ready && observer.entries[1].ready &&
              observer.entries[0].event.key==4 && observer.entries[0].event.origin==MacSpeedEditorEvents::Origin::Press &&
              observer.entries[1].event.origin==MacSpeedEditorEvents::Origin::Release,
              "shared routing tap records physical press and release without a second enqueue hook");
        drain(selector,value);check(selector==311 && value==1,"Native-profile press passes while recording");
        drain(selector,value);check(selector==311 && value==0 && calls==2,"Native-profile release passes exactly once while recording");
        SpeedEditorInputLease traceLease;traceLease.release();
        check(!observer.capture.token() && R::state().accepting,"stopping capture leaves runtime admission intact");
        edge(4,true);check(observer.next==2 && calls==3,"disarmed tap records nothing and still forwards input");
        reset();check(R::speedEditorDevice(R::state(),reinterpret_cast<std::uintptr_t>(device.data())),"fixture physical device matches guarded subtype");routing.publish({{4,311,41},{5,312,42}});
        edge(4,true);edge(4,true);edge(4,false);push(nullptr,999,17,0);drain(selector,value);
        check(selector==999 && value==17,"owned pairs/repeats consumed; unrelated native node forwarded unchanged");
        check(calls==4 && R::state().down.empty() && R::tagCount(R::state())==0,"native enqueue called once per edge and metadata drained");
        check(routing.takeReady().empty(),"command waits for physical source callback completion");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto ready=routing.takeReady();check(ready.size()==1 && ready[0].token==41,"repeat press queues exactly one chosen-button command");
        reset();routing.publish({{5,312,51}});edge(5,true);drain(selector,value);routing.publish({{5,312,52}});edge(5,false);drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        check(routing.takeReady().empty() && R::state().down.empty(),"profile switch drops old command while suppressing old release");
        reset();routing.publish({{4,311,61}});edge(4,true);drain(selector,value);R::reject(R::state(),"fixture-failure");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        check(routing.takeReady().empty() && *routing.failure(),"terminal failure invalidates queued command delivery");edge(4,false);drain(selector,value);
        reset();routing.publish({{4,311,71}});for(int i=0;i<8;++i)edge(4,true);
        check(nodes.size()==6 && R::tagCount(R::state())==6,"native selector eviction does not leave stale node tags");
        MacSpeedEditorEvents::Frame clear{};clear.arguments[0]=address();clear.arguments[1]=0x70010000;clear.arguments[2]=0x70010200;R::enqueue(clear);
        check(R::tagCount(R::state())==0,"native whole-queue clear removes freed-node provenance");edge(4,false);drain(selector,value);drain(selector,value);
        reset();routing.publish({{4,311,81}});for(int i=0;i<6;++i)edge(4,true);
        MacSpeedEditorEvents::Frame mixed{};mixed.arguments[0]=address();mixed.arguments[1]=311;mixed.arguments[2]=2;mixed.arguments[3]=1;R::enqueue(mixed);drain(selector,value);
        check(selector==311 && value==2 && !R::state().accepting && *routing.failure(),"mixed coalescing preserves incoming native contribution and halts custom delivery");edge(4,false);drain(selector,value);
        reset();routing.publish({{4,311,91}});edge(4,true);check(!routing.release(),"shutdown retains suppression while owned edge remains");edge(4,false);drain(selector,value);check(routing.release(),"shutdown restores after owned pair drains");
        reset();routing.publish({{4,311,99}});edge(4,true);R::retireReceiver(R::state(),address());nodes.clear();relink();
        push(nullptr,311,1,0);drain(selector,value);
        check(selector==311 && value==1 && R::tagCount(R::state())==0 && *routing.failure(),"receiver retirement removes tags before allocator address reuse");
        edge(4,false);drain(selector,value);check(selector==0 && R::state().down.empty(),"retired receiver still drains outstanding owned release without delivery");
        reset();routing.publish({{4,311,100}});corruptNext=true;edge(4,true);
        check(R::state().down.empty() && !R::state().accepting && *routing.failure(),"failed new press tagging rolls back ownership and reports failure");
        edge(4,false);drain(selector,value);drain(selector,value);check(selector==311 && value==0,"failed unowned press retains its native release");
        reset();routing.publish({{4,311,101}});put(device.data()+0x2e0,0xda11);edge(4,true);drain(selector,value);
        check(selector==311 && value==1 && R::state().down.empty(),"Replay Editor never acquires Speed Editor profile ownership");
        reset();R::state().accepting=false;
        std::printf("speed editor native routing failures=%d\n",failures);return failures?1:0;
    }
};
}
int main(int argc,char **argv) {QCoreApplication app(argc,argv);return Unbound::SpeedEditorNativeRoutingTests::run();}
