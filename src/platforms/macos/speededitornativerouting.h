// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorinputlease.h"
#include "speededitorphysicalkeys.h"
#include "keyboardheldjogcapture.h"
#include <CoreFoundation/CoreFoundation.h>
#include <execinfo.h>
#include <algorithm>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace Unbound {
// Owns native queue provenance and whole-button input suppression. Saved profile
// interpretation, command lookup, and GUI command execution belong to callers.
class SpeedEditorNativeRouting {
public:
    struct Mapping {int logicalKey=0,selector=0;std::uint64_t token=0;bool left=false,right=false;int operation=0;bool pressOnly=false;};
    struct Request {std::uint64_t token=0;int logicalKey=0;std::uintptr_t device=0;std::uint64_t epoch=0;int value=1;double time=0;int steps=0;};
    struct Admission {bool ok=false;const char *reason="unsupported-architecture";};
    ~SpeedEditorNativeRouting() {if(pending())release();} // Pinned static callbacks remain safe if shutdown cannot drain.
    Admission acquire();
    static bool acceptsQueueEntry(std::uintptr_t slide,std::uintptr_t entry);
    void publish(std::vector<Mapping> mappings) {
        auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);
        ++s.epoch;s.mappings.clear();s.ready.clear();
        if(s.claimed && !s.accepting)return;
        for(auto mapping:mappings) {
            const auto &inventory=speedEditorPhysicalKeys;
            const auto found=std::find_if(inventory.begin(),inventory.end(),[&](const auto &d){
                return d.logicalKey==mapping.logicalKey && d.selector==mapping.selector;
            });
            if(!mapping.token || found==inventory.end() || s.mappings.count(mapping.logicalKey)) {
                reject(s,"invalid-physical-mapping");return;
            }
            mapping.operation=found->operation;
            mapping.pressOnly=found->pressOnly;
            s.mappings.emplace(mapping.logicalKey,mapping);
        }
        s.reason=s.mappings.empty()?"native-pass-through":"saved-mappings-published";
    }
    // GUI timer only. Source completion is set by that HID runloop after its
    // current report callback returns; no device pointer is used after capture.
    std::vector<Request> takeReady() {
        auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);
        std::vector<Request> result;
        if(!s.accepting || *s.failure || s.ready.empty())return result;
        // A timer can run in a nested native modal loop. In that case the native
        // consumer's global lock still surrounds this callback: defer execution.
        void *frames[128];const auto count=backtrace(frames,128);
        if(count==128)return result;
        for(int i=0;i<count;++i) {
            const auto pc=reinterpret_cast<std::uintptr_t>(frames[i]);
            if(pc>=s.slide+0x102d06018ULL && pc<s.slide+0x102d12a00ULL)return result;
        }
        auto it=s.ready.begin();
        while(it!=s.ready.end()) {
            if(it->request.epoch!=s.epoch)it=s.ready.erase(it);
            else if(it->sequence->queued && it->sequence->sourceComplete.load(std::memory_order_acquire)) {
                result.push_back(it->request);it=s.ready.erase(it);
            } else break;
        }
        return result;
    }
    // Existing owned edges finish through the pinned adapter. New admission and
    // command delivery stop immediately; restore only once their tags are drained.
    bool release() {
        auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);
        if(!pending() && s.claimed)return true; // A second rejected adapter owns no process state.
        s.accepting=false;s.mappings.clear();s.ready.clear();++s.epoch;
        if(!s.down.empty() || tagCount(s)) {s.reason="owned-input-draining";return false;}
        const auto pop=dequeueLease.release(),push=enqueueLease.release();
        const auto d0=deletingLease.release(),d1=destructorLease.release();
        if(!pop.ok() || !push.ok() || !d0.ok() || !d1.ok()) {s.reason="pointer-restoration-pending";return false;}
        s.reason="native-slots-restored";return true;
    }
    bool pending() const {
        return enqueueLease.hasLease() || dequeueLease.hasLease() || destructorLease.hasLease() || deletingLease.hasLease() ||
            enqueueLease.needsProtectionRepair() || dequeueLease.needsProtectionRepair() ||
            destructorLease.needsProtectionRepair() || deletingLease.needsProtectionRepair();
    }
    const char *status() const {
        auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);return s.reason;
    }
    const char *failure() const {
        auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);return s.failure;
    }
    // Entry points are public only for the fixed C ABI thunks below.
    static void enqueue(const MacSpeedEditorEvents::Frame &frame) noexcept;
    static void dequeue(void *receiver,int *selector,int *value,std::uintptr_t caller) noexcept;
    static void destroy(void *receiver,bool deleting) noexcept;
private:
    friend class SpeedEditorNativeRoutingTests;
    struct Sequence {
        Request request;std::uintptr_t receiver=0;std::atomic<bool> sourceComplete{false};bool queued=false;
        int operation=0;
        bool pressOnly=false;
    };
    struct Ready {std::shared_ptr<Sequence> sequence;Request request;};
    struct Tag {
        int selector=0,value=0;std::shared_ptr<Sequence> sequence;
        bool hasNativeContribution=false;int nativeContribution=0;
        double time=0;
    };
    using Node=std::pair<std::uintptr_t,std::uintptr_t>;
    struct TaggedNode {Node node{};Tag tag;bool used=false;};
    static constexpr std::size_t capacity=1024;
    struct State {
        std::recursive_mutex mutex;
        std::uintptr_t slide=0,originalEnqueue=0,originalDequeue=0;
        std::uintptr_t (*managerAddress)()=nullptr;
        bool accepting=false,claimed=false;
        std::uint64_t epoch=0;
        const char *reason="not-acquired";
        const char *failure="";
        std::map<int,Mapping> mappings;
        std::map<Node,std::shared_ptr<Sequence>> down;
        std::array<TaggedNode,capacity> tags;
        std::vector<Ready> ready;
        State() {ready.reserve(capacity);}
    };
    static State &state() {static auto *value=new State;return *value;}
    NativePointerLease enqueueLease,dequeueLease,destructorLease,deletingLease;
    template<class T> static bool read(std::uintptr_t address,T &value) {
        return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
    }
    static double now() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    static void queue(State &s,const std::shared_ptr<Sequence> &sequence,int value,double time,int steps=0) {
        if(s.ready.size()>=capacity){reject(s,"native-command-capacity-exceeded");return;}
        auto request=sequence->request;
        request.value=value;
        request.time=time;
        request.steps=steps;
        if(value==1) {
            const auto first=std::find_if(s.ready.begin(),s.ready.end(),[&](const auto &event){
                return event.sequence==sequence;
            });
            s.ready.insert(first,{sequence,request});
        } else s.ready.push_back({sequence,request});
    }
    static void reject(State &s,const char *reason) {
        s.accepting=false;s.reason=reason;s.failure=reason;s.mappings.clear();
        ++s.epoch;s.ready.clear();
    }
    static bool sourceCompletion(CFRunLoopRef loop,const std::shared_ptr<Sequence> &sequence) {
        auto *owned=new std::shared_ptr<Sequence>(sequence);
        CFRunLoopObserverContext context{};context.info=owned;
        context.release=[](const void *value){delete static_cast<const std::shared_ptr<Sequence> *>(value);};
        const auto observer=CFRunLoopObserverCreate(kCFAllocatorDefault,
            kCFRunLoopBeforeWaiting|kCFRunLoopExit,false,0,
            [](CFRunLoopObserverRef,CFRunLoopActivity,void *info){
                (*static_cast<std::shared_ptr<Sequence> *>(info))->sourceComplete.store(true,std::memory_order_release);
            },&context);
        if(!observer) {delete owned;return false;}
        CFRunLoopAddObserver(loop,observer,kCFRunLoopDefaultMode);
        CFRelease(observer);CFRunLoopWakeUp(loop);return true;
    }
    static std::size_t tagCount(const State &s) {
        return std::count_if(s.tags.begin(),s.tags.end(),[](const auto &tag){return tag.used;});
    }
    static void eraseTag(State &s,Node node) {
        for(auto &slot:s.tags)if(slot.used && slot.node==node) {slot=TaggedNode{};return;}
    }
    static bool takeTag(State &s,Node node,Tag &tag) {
        for(auto &slot:s.tags)if(slot.used && slot.node==node) {tag=slot.tag;slot=TaggedNode{};return true;}
        return false;
    }
    static bool storeTag(State &s,Node node,Tag tag) {
        for(auto &slot:s.tags)if(!slot.used) {slot.node=node;slot.tag=std::move(tag);slot.used=true;return true;}
        return false;
    }
    static bool receiverValid(const State &s,std::uintptr_t receiver) {
        std::uintptr_t vptr=0;return read(receiver,vptr) && vptr==s.slide+0x11d3281d0ULL;
    }
    static bool speedEditorDevice(const State &s,std::uintptr_t device) {
        std::uintptr_t vptr=0;int vendor=0,product=0;unsigned char closing=1;
        return read(device,vptr) && vptr==s.slide+0x11d2e94e8ULL &&
            read(device+0x2dc,vendor) && vendor==0x1edb &&
            read(device+0x2e0,product) && product==0xda0e &&
            read(device+0x288,closing) && !closing;
    }
    static std::uintptr_t evictedNode(std::uintptr_t receiver,int selector) {
        std::uintptr_t node=0;if(!read(receiver+0x290,node))return 0;
        const auto sentinel=receiver+0x288;std::uintptr_t first=0;
        int matches=0;
        // Native enqueue evicts the oldest matching selector on the seventh
        // outstanding entry. Track identity rather than duplicating its queue.
        for(std::size_t count=0;node && node!=sentinel && count<65536;++count) {
            int current=0;std::uintptr_t next=0;
            if(!read(node+0x10,current) || !read(node+8,next))return 0;
            if(current==selector) {if(!first)first=node;if(++matches==6)return first;}
            node=next;
        }
        return 0;
    }
    static void retireReceiver(State &s,std::uintptr_t receiver) {
        bool owned=false;
        for(auto &slot:s.tags)if(slot.used && slot.node.first==receiver) {owned=true;slot=TaggedNode{};}
        for(const auto &sequence:s.ready)if(sequence.sequence->receiver==receiver)owned=true;
        for(const auto &entry:s.down)if(entry.second->receiver==receiver)owned=true;
        if(owned)reject(s,"native-receiver-retired");
    }
    static bool loadedDestructorsMatch(std::uintptr_t slide) {
        QByteArray wrappers(24,Qt::Uninitialized),body(288,Qt::Uninitialized);
        return MacNativeImageVerification::copyMemory(slide+0x101486368ULL,wrappers.data(),wrappers.size()) &&
            QCryptographicHash::hash(wrappers,QCryptographicHash::Sha256).toHex()=="744afc19a27cec0c9fcf42cc315ba9d29779f715479cc4ed398bdef5f11c2199" &&
            MacNativeImageVerification::copyMemory(slide+0x101485f90ULL,body.data(),body.size()) &&
            QCryptographicHash::hash(body,QCryptographicHash::Sha256).toHex()=="e653d172f62f0a777919e1433998e94b17a18967ac15b1c2053cc63609c654b0";
    }
    static bool loadedPopMatches(std::uintptr_t slide) {
        QByteArray bytes(144,Qt::Uninitialized);
        return MacNativeImageVerification::copyMemory(slide+0x101486f3cULL,bytes.data(),bytes.size()) &&
            QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==
                "645a35143681fa33ef975fe80a042752c3708f04283193b4dc3df09d1f16f7e0";
    }
};
} // namespace Unbound

#if defined(__aarch64__)
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRouteFrame(const Unbound::MacSpeedEditorEvents::Frame *frame) {
    Unbound::SpeedEditorNativeRouting::enqueue(*frame);
}
extern "C" __attribute__((naked,used,noinline)) inline void OpenGateSpeedEditorRoutingEnqueue(void *,int,int,int) {
    __asm__ volatile(
        "sub sp, sp, #128\n"
        "stp x0, x1, [sp, #0]\n" "stp x2, x3, [sp, #16]\n"
        "stp x19, x20, [sp, #32]\n" "stp x21, x22, [sp, #48]\n"
        "stp x23, x24, [sp, #64]\n" "stp x25, x26, [sp, #80]\n"
        "stp x27, x28, [sp, #96]\n" "stp x29, x30, [sp, #112]\n"
        "mov x0, sp\n" "bl _OpenGateSpeedEditorRouteFrame\n"
        "ldp x19, x20, [sp, #32]\n" "ldp x21, x22, [sp, #48]\n"
        "ldp x23, x24, [sp, #64]\n" "ldp x25, x26, [sp, #80]\n"
        "ldp x27, x28, [sp, #96]\n" "ldp x29, x30, [sp, #112]\n"
        "add sp, sp, #128\n" "ret\n");
}
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRoutingDestroy(void *receiver) {
    Unbound::SpeedEditorNativeRouting::destroy(receiver,false);
}
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRoutingDelete(void *receiver) {
    Unbound::SpeedEditorNativeRouting::destroy(receiver,true);
}
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRoutingDequeue(void *receiver,int *selector,int *value) {
    Unbound::SpeedEditorNativeRouting::dequeue(receiver,selector,value,
        reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
#endif

namespace Unbound {
inline bool SpeedEditorNativeRouting::acceptsQueueEntry(std::uintptr_t slide,std::uintptr_t entry) {
#if defined(__aarch64__)
    auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);
    return s.claimed && s.slide==slide && s.originalEnqueue==slide+0x1014869f4ULL &&
        entry==reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRoutingEnqueue);
#else
    (void)slide;(void)entry;return false;
#endif
}
inline SpeedEditorNativeRouting::Admission SpeedEditorNativeRouting::acquire() {
#if defined(__aarch64__)
    auto &s=state();std::lock_guard<std::recursive_mutex> lock(s.mutex);
    if(pending())return s.claimed && s.accepting?Admission{true,s.reason}:Admission{false,s.reason};
    if(s.claimed)return {false,"runtime-already-created"};
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return {false,image.status};
    if(!SpeedEditorInputLease::codeMatches(image.slide) || !loadedPopMatches(image.slide) || !loadedDestructorsMatch(image.slide))return {false,"loaded-code-mismatch"};
    Dl_info info{};
    if(!dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorRoutingEnqueue),&info) || !info.dli_fname ||
       !dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE))return {false,"callback-code-cannot-be-pinned"};
    s.slide=image.slide;s.originalEnqueue=s.slide+0x1014869f4ULL;s.originalDequeue=s.slide+0x101486f3cULL;
    s.managerAddress=reinterpret_cast<std::uintptr_t (*)()>(s.slide+0x1009b04f4ULL);
    const auto d1=destructorLease.acquire(s.slide+0x11d3281d0ULL,s.slide+0x101486368ULL,
        reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRoutingDestroy));
    if(!d1.ok()) {release();return {false,"destructor-slot-unavailable"};}
    const auto d0=deletingLease.acquire(s.slide+0x11d3281d8ULL,s.slide+0x10148636cULL,
        reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRoutingDelete));
    if(!d0.ok()) {release();return {false,"deleting-destructor-slot-unavailable"};}
    const auto push=enqueueLease.acquire(s.slide+0x11d328220ULL,s.originalEnqueue,
        reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRoutingEnqueue));
    if(!push.ok()) {release();return {false,"enqueue-slot-unavailable"};}
    const auto pop=dequeueLease.acquire(s.slide+0x11d328228ULL,s.originalDequeue,
        reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRoutingDequeue));
    if(!pop.ok()) {release();return {false,"dequeue-slot-unavailable"};}
    s.claimed=true;s.accepting=true;s.reason="native-routing-acquired";return {true,s.reason};
#else
    return {};
#endif
}
inline void SpeedEditorNativeRouting::destroy(void *receiver,bool deleting) noexcept {
    auto &s=state();std::uintptr_t original=0;
    {
        std::lock_guard<std::recursive_mutex> lock(s.mutex);
        retireReceiver(s,reinterpret_cast<std::uintptr_t>(receiver));
        original=s.slide+(deleting?0x10148636cULL:0x101486368ULL);
    }
    // The native owner has ended this receiver's lifetime. Do not hold our
    // metadata mutex while arbitrary native cleanup waits on other threads.
    try {reinterpret_cast<void (*)(void *)>(original)(receiver);}
    catch(...) {std::lock_guard<std::recursive_mutex> lock(s.mutex);reject(s,"native-destructor-exception");}
}
inline void SpeedEditorNativeRouting::enqueue(const MacSpeedEditorEvents::Frame &frame) noexcept {
    auto &s=state();
    bool forwarded=false,newDown=false,tagged=false;
    Node physical{};
    try {
        std::lock_guard<std::recursive_mutex> lock(s.mutex);
        const auto receiver=frame.arguments[0];const auto selector=int(frame.arguments[1]);
        const auto value=int(frame.arguments[2]);const auto coalesce=int(frame.arguments[3]);
        const bool clearsQueue=selector==0x70010000 && (std::uint32_t(value)&0x70010200U)==0x70010200U;
        const auto origin=MacSpeedEditorEvents::origin(frame.link,s.slide);
        const bool beginOperation=frame.link==s.slide+0x1009b3e28ULL;
        const bool endOperation=frame.link==s.slide+0x1009b0ee0ULL && selector==306;
        const bool trackedSelector=beginOperation || endOperation || origin==MacSpeedEditorEvents::Origin::Press ||
                                   origin==MacSpeedEditorEvents::Origin::Release;
        if(origin==MacSpeedEditorEvents::Origin::HeldDial && selector==307 && coalesce==0 && !s.down.empty()) {
            const auto device=frame.preserved[2];
            for(const auto &held:s.down) {
                const auto &active=held.second;
                if(held.first.first!=device || !active->operation || active->receiver!=receiver)continue;
                if(s.accepting && active->request.epoch==s.epoch && value) {
                    const auto mapping=s.mappings.find(active->request.logicalKey);
                    if(mapping!=s.mappings.end() && (value<0?mapping->second.left:mapping->second.right))
                        queue(s,active,2,now(),value);
                }
                return;
            }
        }
        if(s.accepting && selector==557 && coalesce==1 && MacSpeedEditorEvents::origin(frame.link,s.slide)==MacSpeedEditorEvents::Origin::Dial) {
            const auto device=frame.preserved[2];int mode=0;
            if(speedEditorDevice(s,device) && read(device+0x90,mode) && mode==1) {
                if(KeyboardHeldJogCapture::offer(value))return;
                for(const auto &held:s.down) {
                    if(held.first.first!=device || held.second->request.epoch!=s.epoch)continue;
                    const auto mapping=s.mappings.find(held.second->request.logicalKey);
                    if(mapping==s.mappings.end() || !value ||
                       !(value<0?mapping->second.left:mapping->second.right))continue;
                    queue(s,held.second,2,now(),value);
                    return;
                }
            }
        }
        if(!trackedSelector && !clearsQueue && !(coalesce && tagCount(s))) {
            forwarded=true;
            reinterpret_cast<void (*)(void *,int,int,int)>(s.originalEnqueue)(reinterpret_cast<void *>(receiver),selector,value,coalesce);
            return;
        }
        const bool press=beginOperation || (origin==MacSpeedEditorEvents::Origin::Press && value==1);
        const bool release=endOperation || (origin==MacSpeedEditorEvents::Origin::Release && value==0);
        const auto device=frame.preserved[press?0:1];const auto key=int(frame.preserved[2]);
        physical={device,std::uintptr_t(key)};
        std::shared_ptr<Sequence> sequence;
        const bool valid=receiverValid(s,receiver);
        const bool operation=beginOperation || endOperation;
        if(valid && coalesce==0 && (press || release) && (operation || int(frame.preserved[3])==selector)) {
            if(release) {
                const auto down=s.down.find(physical);
                if(down!=s.down.end() && down->second->operation==(operation?value:0)) {
                    sequence=down->second;
                    s.down.erase(down);
                }
            } else if(s.down.count(physical)) {
                sequence=s.down.find(physical)->second;
            } else if(s.accepting) {
                const auto mapping=s.mappings.find(key);
                int held=0,owner=0;std::uint64_t pressed=0;
                if(mapping!=s.mappings.end() && mapping->second.selector==selector && speedEditorDevice(s,device) &&
                   mapping->second.operation==(operation?value:0) && read(device+0xa0,held) &&
                   held==mapping->second.operation && (!operation || (read(device+0xa4,owner) && owner==key)) &&
                   read(device+0x88,pressed) &&
                   (!pressed || std::count_if(s.down.begin(),s.down.end(),[device](const auto &entry){
                       return entry.first.first==device;
                   })==int(pressed))) {
                    if(tagCount(s)+2*s.down.size()+2>=capacity) {
                        reject(s,"native-provenance-capacity-exceeded");
                    } else {
                    const auto manager=s.managerAddress();
                    CFRunLoopRef nativeLoop=nullptr;
                    if(read(manager+0xa8,nativeLoop) && nativeLoop && nativeLoop==CFRunLoopGetCurrent()) {
                        sequence=std::make_shared<Sequence>();
                        sequence->operation=mapping->second.operation;
                        sequence->pressOnly=mapping->second.pressOnly;
                        sequence->request={mapping->second.token,key,device,s.epoch};sequence->receiver=receiver;
                        if(sourceCompletion(nativeLoop,sequence)) {
                            if(!sequence->pressOnly) {
                                s.down.emplace(physical,sequence);
                                newDown=true;
                            }
                            s.failure="";s.reason="native-routing-active";
                        } else {sequence.reset();s.failure=s.reason="physical-source-completion-unavailable";}
                    } else s.failure=s.reason="physical-source-runloop-unverified";
                    }
                }
            }
        }
        if(!sequence && !tagCount(s)) {
            forwarded=true;
            reinterpret_cast<void (*)(void *,int,int,int)>(s.originalEnqueue)(reinterpret_cast<void *>(receiver),selector,value,coalesce);
            return;
        }
        const auto evicted=valid && !clearsQueue?evictedNode(receiver,selector):0;
        Tag merged;
        if(coalesce && evicted) {
            for(const auto &slot:s.tags)if(slot.used && slot.node==Node{receiver,evicted})merged=slot.tag;
        }
        // Serialize provenance across both wrappers. The native implementation
        // retains activity bookkeeping, queue locks, coalescing, and allocations.
        forwarded=true;
        reinterpret_cast<void (*)(void *,int,int,int)>(s.originalEnqueue)(
            reinterpret_cast<void *>(receiver),selector,value,coalesce);
        if(clearsQueue)for(auto &slot:s.tags)if(slot.used && slot.node.first==receiver)slot=TaggedNode{};
        if(evicted)eraseTag(s,{receiver,evicted});
        if(valid) {
            std::uintptr_t node=0;int actualSelector=0,actualValue=0;
            if(read(receiver+0x288,node) && node!=receiver+0x288 &&
               read(node+0x10,actualSelector) && read(node+0x14,actualValue)) {
                eraseTag(s,{receiver,node}); // Allocator reuse never inherits provenance.
                if(merged.sequence) {
                    // Preserve the exact incoming unowned contribution while
                    // removing the owned value carried into this native merge.
                    const auto nativeValue=std::uint32_t(value)+std::uint32_t(merged.nativeContribution);
                    tagged=storeTag(s,{receiver,node},{actualSelector,actualValue,merged.sequence,true,int(nativeValue)});
                    reject(s,"native-mixed-provenance-coalescing");
                } else if(sequence && actualSelector==selector && actualValue==value) {
                    tagged=storeTag(s,{receiver,node},{selector,value,sequence,false,0,now()});
                    if(!tagged)reject(s,"native-provenance-capacity-exceeded");
                } else if(sequence)reject(s,"native-queue-provenance-mismatch");
            } else if(sequence)reject(s,"native-queue-node-unreadable");
        }
        if(newDown && !tagged)s.down.erase(physical);
    } catch(...) {
        // Original native queue allocation failure cannot safely cross the naked
        // capture thunk; disable admission without invoking any command.
        std::lock_guard<std::recursive_mutex> lock(s.mutex);
        reject(s,"native-routing-exception");
        if(newDown && !tagged)s.down.erase(physical);
        if(!forwarded)try {
            reinterpret_cast<void (*)(void *,int,int,int)>(s.originalEnqueue)(
                reinterpret_cast<void *>(frame.arguments[0]),int(frame.arguments[1]),int(frame.arguments[2]),int(frame.arguments[3]));
        } catch(...) {}
    }
}
inline void SpeedEditorNativeRouting::dequeue(void *object,int *selector,int *value,std::uintptr_t caller) noexcept {
    auto &s=state();
    try {
        std::lock_guard<std::recursive_mutex> lock(s.mutex);
        const auto receiver=reinterpret_cast<std::uintptr_t>(object);
        if(!tagCount(s)) {
            reinterpret_cast<void (*)(void *,int *,int *)>(s.originalDequeue)(object,selector,value);return;
        }
        for(;;) {
            std::uintptr_t node=0;
            const bool readable=receiverValid(s,receiver) && read(receiver+0x290,node);
            Tag tag;bool owned=false;
            if(readable)owned=takeTag(s,{receiver,node},tag);
            reinterpret_cast<void (*)(void *,int *,int *)>(s.originalDequeue)(object,selector,value);
            if(!owned)return;
            if(*selector!=tag.selector || *value!=tag.value) {
                reject(s,"native-queue-provenance-mismatch");return;
            }
            if(tag.hasNativeContribution) {*value=tag.nativeContribution;return;}
            const bool down=tag.sequence->operation?*selector!=306:*value==1;
            if(!down || !tag.sequence->queued) {
                tag.sequence->queued=true;
                if(caller==s.slide+0x1010cbfbcULL && tag.sequence->request.epoch==s.epoch && s.accepting) {
                    queue(s,tag.sequence,down?1:0,tag.time);
                    if(down && tag.sequence->pressOnly)queue(s,tag.sequence,0,tag.time);
                } else if(caller!=s.slide+0x1010cbfbcULL)reject(s,"native-consumer-unverified");
            }
            // Consume exactly the owned original node, then obtain a genuine
            // next native node or its native empty result. No invented no-op.
        }
    } catch(...) {std::lock_guard<std::recursive_mutex> lock(s.mutex);reject(s,"native-routing-exception");}
}
} // namespace Unbound
