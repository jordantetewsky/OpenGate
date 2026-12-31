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
        s.slide=0x1000;
        s.managerAddress=&managerAddress;
        s.originalEnqueue=reinterpret_cast<std::uintptr_t>(&push);s.originalDequeue=reinterpret_cast<std::uintptr_t>(&pop);
        receiver={};device={};manager={};nodes.clear();calls=0;corruptNext=false;
        put(receiver.data(),s.slide+0x11d3281d0ULL);put(manager.data()+0xa8,CFRunLoopGetCurrent());
        put(device.data(),s.slide+0x11d2e94e8ULL);put(device.data()+0x2dc,0x1edb);put(device.data()+0x2e0,0xda0e);relink();
    }
    static void edge(int key,bool press) {
        MacSpeedEditorEvents::Frame f{};auto &s=R::state();
        const auto &keys=speedEditorPhysicalKeys;
        const auto match=std::find_if(keys.begin(),keys.end(),[key](const auto &item){return item.logicalKey==key;});
        const int selector=match==keys.end()?0:match->selector;
        f.arguments[0]=address();f.arguments[1]=selector;f.arguments[2]=press?1:0;
        f.preserved[press?0:1]=reinterpret_cast<std::uintptr_t>(device.data());f.preserved[2]=key;f.preserved[3]=selector;
        f.link=s.slide+(press?0x1009b399cULL:0x1009b0e48ULL);
        if(match!=keys.end() && match->operation) {
            f.arguments[1]=press?selector:306;
            f.arguments[2]=match->operation;
            f.link=s.slide+(press?0x1009b3e28ULL:0x1009b0ee0ULL);
            put(device.data()+0xa0,press?match->operation:0);
            put(device.data()+0xa4,press?key:0);
        }
        R::enqueue(f);
    }
    static void drain(int &selector,int &value) {R::dequeue(receiver.data(),&selector,&value,R::state().slide+0x1010cbfbcULL);}
public:
    static int run() {
        R routing;int selector=0,value=0;
        reset();check(R::speedEditorDevice(R::state(),reinterpret_cast<std::uintptr_t>(device.data())),"fixture physical device matches guarded subtype");routing.publish({{4,311,41},{5,312,42}});
        edge(4,true);
        edge(4,true);edge(4,false);push(nullptr,999,17,0);drain(selector,value);
        check(selector==999 && value==17,"owned pairs/repeats consumed; unrelated native node forwarded unchanged");
        check(calls==4 && R::state().down.empty() && R::tagCount(R::state())==0,"native enqueue called once per edge and metadata drained");
        check(routing.takeReady().empty(),"command waits for physical source callback completion");
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto ready=routing.takeReady();check(ready.size()==2 && ready[0].token==41 && ready[0].value==1 && ready[1].value==0,"repeat press queues one down and one release");
        reset();routing.publish({{4,311,43,true,true}});
        put(device.data()+0x90,1);
        edge(4,true);
        MacSpeedEditorEvents::Frame turn{};
        turn.arguments[0]=address();turn.arguments[1]=557;turn.arguments[2]=3;turn.arguments[3]=1;
        turn.preserved[2]=reinterpret_cast<std::uintptr_t>(device.data());
        turn.link=R::state().slide+0x1009b0bd4ULL;
        R::enqueue(turn);
        turn.arguments[2]=-2;R::enqueue(turn);
        edge(4,false);drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto jog=routing.takeReady();
        check(jog.size()==4 && jog[0].value==1 && jog[1].steps==3 && jog[2].steps==-2 && jog[3].value==0,
              "held jog deltas and reversal remain between the originating press and release");
        reset();routing.publish({{15,314,61,true,true},{17,316,62,false,false}});
        put(device.data()+0x90,1);
        std::array<unsigned char,32> payload{};
        put(payload.data(),R::state().slide+0x11d2e9708ULL);
        put(payload.data()+8,1./192.);
        put(payload.data()+0x18,reinterpret_cast<std::uintptr_t>(device.data()));
        R::state().originalDial=[](void *){};
        edge(15,true);
        R::dial(payload.data());
        R::dial(payload.data());
        edge(17,true);
        put(payload.data()+8,-1./96.);
        R::dial(payload.data());
        edge(17,false);
        R::state().originalDial=[](void *) {
            MacSpeedEditorEvents::Frame f{};
            f.arguments[0]=address();f.arguments[1]=557;f.arguments[2]=2;f.arguments[3]=1;
            f.preserved[2]=reinterpret_cast<std::uintptr_t>(device.data());
            f.link=R::state().slide+0x1009b0bd4ULL;
            R::enqueue(f);
        };
        R::dial(payload.data());
        edge(15,false);
        drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto chord=routing.takeReady();
        check(chord.size()==7 && chord[0].value==1 && chord[1].steps==1 && chord[2].logicalKey==17 &&
              chord[3].steps==-1 && chord[4].logicalKey==17 && chord[4].value==0 && chord[5].steps==2 &&
              chord[6].value==0,"suppressed turns, chord edges and native turns occur once in physical order");
        reset();routing.publish({{29,0,71,true,true},{30,0,72,true,true},{28,0,73,true,true}});
        put(device.data()+0x90,1);R::enqueue(turn);
        put(device.data()+0x90,3);R::enqueue(turn);R::enqueue(turn);
        put(device.data()+0x90,2);
        turn.link=R::state().slide+0x1009b0c74ULL;
        turn.arguments[1]=598;turn.arguments[3]=0;R::enqueue(turn);
        turn.arguments[2]=0;R::enqueue(turn);drain(selector,value);
        const auto modes=routing.takeReady();
        check(modes.size()==4 && modes[0].logicalKey==29 && modes[1].logicalKey==30 &&
              modes[2].logicalKey==30 && modes[3].logicalKey==28 && selector==598 && value==0,
              "mode persists across turns and Shuttle stop remains native");
        turn.link=R::state().slide+0x1009b0bd4ULL;
        turn.arguments[1]=557;turn.arguments[3]=1;
        reset();routing.publish({{7,294,44,false,true}});
        put(device.data()+0x90,1);
        edge(7,true);turn.arguments[2]=-1;R::enqueue(turn);
        drain(selector,value);
        check(selector==557 && value==-1,"unassigned direction passes through native jog");
        edge(7,false);drain(selector,value);
        for(const auto &key:speedEditorPhysicalKeys) {
            reset();routing.publish({{key.logicalKey,key.selector,45,true,true}});
            edge(key.logicalKey,true);
            if(key.operation) {
                turn.link=R::state().slide+0x1009b0c08ULL;
                turn.arguments[1]=307;
                turn.arguments[2]=2;
                turn.arguments[3]=0;
                R::enqueue(turn);
            }
            if(!key.pressOnly)edge(key.logicalKey,false);
            drain(selector,value);
            CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
            const auto pair=routing.takeReady();
            check(selector==0 && pair.size()==(key.operation?3:2) && pair.front().value==1 &&
                  pair.back().value==0 && (!key.operation || pair[1].steps==2) && R::state().down.empty(),
                  "physical button owns both edges exactly once");
        }
        reset();routing.publish({{11,298,47,true,true}});
        edge(11,true);
        turn.link=R::state().slide+0x1009b0c08ULL;
        turn.arguments[1]=307;turn.arguments[2]=-5;turn.arguments[3]=0;R::enqueue(turn);
        edge(11,false);drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto held=routing.takeReady();
        check(held.size()==3 && held[0].value==1 && held[1].steps==-5 && held[2].value==0 &&
              selector==0 && R::state().down.empty(),"Roll owns the transaction and preserves signed dial motion");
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
