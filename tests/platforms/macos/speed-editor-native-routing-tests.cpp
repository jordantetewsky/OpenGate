// SPDX-License-Identifier: MIT
#include "../../../src/platforms/macos/speededitornativerouting.h"
#include "speed-editor-gesture-matrix.h"
#include <QCoreApplication>
#include <cstring>
#include <cstdio>
#include <list>

namespace Unbound {
class SpeedEditorNativeRoutingTests {
    using R=SpeedEditorNativeRouting;
    friend class SpeedEditorGestureMatrix<SpeedEditorNativeRoutingTests>;
    static auto &state(){return R::state();}
    struct QueueNode {std::uintptr_t prev=0,next=0;int selector=0,value=0;};
    inline static std::array<unsigned char,0x300> receiver{},device{},manager{},history{};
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
        auto &s=R::state();s.down.clear();s.observedButtons.clear();s.observations.clear();s.ready.clear();s.tags={};s.mappings.clear();s.accepting=true;s.claimed=false;s.failure="";++s.epoch;
        s.slide=0x1000;
        history={};
        s.reportHistory=reinterpret_cast<std::uintptr_t>(history.data());
        s.managerAddress=&managerAddress;
        s.originalEnqueue=reinterpret_cast<std::uintptr_t>(&push);s.originalDequeue=reinterpret_cast<std::uintptr_t>(&pop);
        receiver={};device={};manager={};nodes.clear();calls=0;corruptNext=false;
        put(receiver.data(),s.slide+0x11d3281d0ULL);put(manager.data()+0xa8,CFRunLoopGetCurrent());
        put(device.data(),s.slide+0x11d2e94e8ULL);put(device.data()+0x2dc,0x1edb);put(device.data()+0x2e0,0xda0e);relink();
        pressedKey(0);
    }
    static void reportedKeys(int first,int second=0) {
        if(second && second<first)std::swap(first,second);
        const auto base=R::state().reportHistory;
        put(history.data(),base+0x40);
        put(history.data()+0x60,reinterpret_cast<std::uintptr_t>(device.data()));
        put(history.data()+0x68,base+0x100);
        put(history.data()+0x70,base+0x100);
        put(history.data()+0x78,std::uint64_t(second?2:1));
        put(history.data()+0x108,second?base+0x120:std::uintptr_t{});
        put(history.data()+0x110,base+0x70);
        put(history.data()+0x11a,std::uint16_t(first));
        put(history.data()+0x130,base+0x100);
        put(history.data()+0x13a,std::uint16_t(second));
    }
    static void pressedKey(int key) {
        const auto sentinel=reinterpret_cast<std::uintptr_t>(device.data()+0x80);
        const auto node=reinterpret_cast<std::uintptr_t>(device.data()+0x100);
        put(device.data()+0x78,key?node:sentinel);
        put(device.data()+0x80,key?node:std::uintptr_t{});
        put(device.data()+0x88,std::uint64_t(key!=0));
        put(device.data()+0x110,sentinel);
        put(device.data()+0x11c,key);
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
            if(press) {
                f.preserved[2]=managerAddress();
                f.preserved[3]=match->operation;
            }
        }
        R::enqueue(f);
        if(!press && match!=keys.end() && match->pairedOperationRelease()) {
            f.arguments[1]=selector;
            f.arguments[2]=0;
            f.link=s.slide+0x1009b0e48ULL;
            R::enqueue(f);
        }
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
        put(payload.data()+8,2.5);
        put(payload.data()+0x18,reinterpret_cast<std::uintptr_t>(device.data()));
        R::state().originalDial=[](void *){};
        edge(15,true);
        pressedKey(15);
        R::dial(payload.data());
        R::dial(payload.data());
        edge(17,true);
        put(payload.data()+8,-5.);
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
        SpeedEditorDialInput fallback;
        reset();
        R::Mapping modifier{17,316,62};
        modifier.modifier=true;
        modifier.dialPartners={16};
        routing.publish({{16,315,61,true,true},modifier});
        put(device.data()+0x90,1);
        edge(16,true);
        pressedKey(16);
        reportedKeys(16,17);
        R::state().originalDial=[](void *){};
        R::dial(payload.data());
        reportedKeys(16);
        R::dial(payload.data());
        edge(16,false);
        drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto silentChord=routing.takeReady();
        check(silentChord.size()==6 && silentChord[1].logicalKey==17 && silentChord[1].value==1 &&
              silentChord[2].steps==-1 && silentChord[3].logicalKey==17 && silentChord[3].value==0 &&
              silentChord[4].steps==-1 && silentChord[5].value==0,"physical modifier without a selector is scoped to its turns");
        reset();
        routing.publish({{16,315,61,true,true},modifier});
        put(device.data()+0x90,1);
        edge(17,true);
        pressedKey(17);
        reportedKeys(16,17);
        R::dial(payload.data());
        drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto reversed=routing.takeReady();
        check(reversed.size()==3 && reversed[0].logicalKey==17 && reversed[1].logicalKey==16 &&
              reversed[1].value==1 && reversed[2].steps==-1,"modifier first recovers the suppressed drag key");
        reportedKeys(17);
        const auto released=routing.takeReady();
        check(released.size()==1 && released[0].logicalKey==16 && !released[0].value,
              "releasing DIS ends the drag without waiting for a further turn");
        SpeedEditorNativeJog jogSpeed;
        SpeedEditorPrecision::Rates rates;
        rates.fill(GestureSpeed::Mode::Normal);
        rates[0]=GestureSpeed::Mode::Fine;
        jogSpeed.setRates(rates);
        check(!jogSpeed.step(1,1,1.) && !jogSpeed.step(1,1,1.1) && jogSpeed.step(1,2,1.2)==1 &&
              !jogSpeed.step(1,3,1.3) && !jogSpeed.step(1,1,2.),"fine jog accumulates only within one gesture");
        rates[0]=GestureSpeed::Mode::Normal;
        jogSpeed.setRates(rates);
        check(fallback.fallback(0.087890625)==0 && fallback.fallback(0.966796875)==0 &&
              fallback.fallback(8.263671875)==1 && fallback.fallback(4.9228515625)==1,
              "small raw reports accumulate instead of skipping swatches or discarding larger reports");
        fallback.delivered();
        check(fallback.fallback(-12.2197265625)==-2 && fallback.fallback(5.)==1,
              "reversal keeps the new direction and clears the old fraction");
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
            if(!key.silentRelease)edge(key.logicalKey,false);
            drain(selector,value);
            CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
            const auto pair=routing.takeReady();
            check(selector==0 && pair.size()==(key.operation?3:2) && pair.front().value==1 &&
                  pair.back().value==0 && (!key.operation || pair[1].steps==2) && R::state().down.empty(),
                  "physical button owns both edges exactly once");
        }
        for(const auto &key:speedEditorPhysicalKeys) {
            if(!key.silentRelease)continue;
            reset();routing.publish({{key.logicalKey,key.selector,48,true,true}});
            turn.link=R::state().slide+0x1009b0bd4ULL;
            turn.arguments[1]=557;
            turn.arguments[3]=1;
            put(device.data()+0x90,1);
            edge(key.logicalKey,true);
            pressedKey(key.logicalKey);
            drain(selector,value);
            CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
            const auto press=routing.takeReady();
            check(press.size()==1 && press.front().value==1 && routing.takeReady().empty(),
                  "silent-release button remains down until the native tree changes");
            put(device.data()+0x88,std::uint64_t{});
            check(routing.takeReady().empty(),"inconsistent snapshot does not release a hold");
            pressedKey(key.logicalKey);
            turn.arguments[2]=-2;
            R::enqueue(turn);
            pressedKey(0);
            const auto release=routing.takeReady();
            check(release.size()==2 && release.front().steps==-2 && release.back().value==0 &&
                  routing.takeReady().empty() && R::state().down.empty(),
                  "the final turn precedes one release without a native key-up selector");
        }
        reset();routing.publish({});
        SpeedEditorMonitorFeed::subscribe([](const auto &){});
        edge(10,true);pressedKey(10);
        const auto trim=routing.takeReady();
        rates[int(SpeedEditorPrecision::Operation::Trim)]=GestureSpeed::Mode::Fine;
        routing.setRates(rates);
        turn.link=R::state().slide+0x1009b0c08ULL;
        turn.arguments[1]=307;turn.arguments[2]=4;turn.arguments[3]=0;
        R::enqueue(turn);
        drain(selector,value);
        drain(selector,value);
        check(selector==307 && value==1,"native Trim uses its own Fine setting");
        rates.fill(GestureSpeed::Mode::Normal);
        routing.setRates(rates);
        pressedKey(0);
        const auto trimUp=routing.takeReady();
        check(trim.size()==1 && trim.front().logicalKey==10 && trimUp.size()==1 && !trimUp.front().value,
              "a native trim with no release selector clears its monitor light");
        nodes.clear();relink();
        edge(16,true);pressedKey(16);
        const auto nativePress=routing.takeReady();
        pressedKey(0);
        const auto nativeRelease=routing.takeReady();
        check(nativePress.size()==1 && nativePress.front().value==1 && nativeRelease.size()==1 &&
              nativeRelease.front().value==0 && nodes.size()==1,"native DIS clears its light without adding a Resolve command");
        SpeedEditorMonitorFeed::subscribe({});
        reset();routing.publish({{15,314,49,true,true}});
        edge(15,true);pressedKey(15);drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        routing.takeReady();
        pressedKey(0);edge(15,true);pressedKey(15);
        drain(selector,value);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
        const auto repeated=routing.takeReady();
        check(repeated.size()==2 && repeated.front().value==0 && repeated.back().value==1,
              "a second physical press between GUI polls closes the preceding hold first");
        put(device.data()+0x288,static_cast<unsigned char>(1));
        check(routing.takeReady().empty() && *routing.failure() && R::state().down.empty(),
              "device removal cancels instead of committing a preview");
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
        failures+=SpeedEditorGestureMatrix<SpeedEditorNativeRoutingTests>{}.run();
        std::printf("speed editor native routing failures=%d\n",failures);return failures?1:0;
    }
};
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QTemporaryDir diagnostics;
    if(!diagnostics.isValid())return 1;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",diagnostics.path().toUtf8());
    const auto result=Unbound::SpeedEditorNativeRoutingTests::run();
    Unbound::flushDiagnostics();
    return result;
}
