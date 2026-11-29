// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativetransport.h"
#include <pthread.h>

extern "C" void OpenGateSpeedEditorTransportPost(QObject *,QEvent *,int);
extern "C" {__attribute__((used)) inline Unbound::MacSpeedEditorNativeFrame::FastPass OpenGateSpeedEditorTransportPostFastPass;}
namespace Unbound::MacSpeedEditorNativeTransportDispatch {
// Adapts verified native reader/event boundaries to correspondence receipts,
// forwarding native calls once and preserving their exception/lifetime rules.
namespace T=MacSpeedEditorNativeTransport;
namespace N=MacSpeedEditorNativeNodeOwnership;
using Frame=MacSpeedEditorNativeFrame::Frame;
using CustomEvent=void (*)(QObject *,QEvent *);
using Destroy=void (*)(void *);
struct State {
    std::atomic<std::uintptr_t> slide{0},post{0},customEvent{0},eventDestroy{0},eventDelete{0},ownerDestroy{0},ownerDelete{0};
};
inline State &state(){static auto *value=new State;return *value;}
struct Window {T::Handle handle=0;std::uintptr_t event=0,link=0;};
struct ReadScope {std::uintptr_t event=0,link=0;T::Handle popped=0;ReadScope *previous=nullptr;};
struct Thread {ReadScope *read=nullptr;std::array<Window,8> windows{};};
inline Thread &thread(){static thread_local Thread value;return value;}
inline bool knownReader(std::uintptr_t link){return link==0x102d061b4ULL || link==0x102d02f00ULL;}
inline void finish(Window &window,bool normal) noexcept {
    if(!window.handle)return;
    const auto current=window;window={};
    T::broker().consumerFinished(current.handle,normal,current.link==0x102d02f00ULL);
}
inline bool eventOnStack(std::uintptr_t event,std::uintptr_t slide) {
    const auto top=reinterpret_cast<std::uintptr_t>(pthread_get_stackaddr_np(pthread_self()));
    const auto size=pthread_get_stacksize_np(pthread_self());std::uintptr_t vptr=0;
    return event>=top-size && event<=top-0x5c &&
        MacNativeImageVerification::copyMemory(event,&vptr,sizeof(vptr)) && vptr==slide+0x11d305ae0ULL;
}
inline int read(void *event,std::uintptr_t link,MacSpeedEditorNativeConsumer::ReaderAt next) {
    const auto slide=state().slide.load(std::memory_order_relaxed),site=link-slide;
    const auto address=reinterpret_cast<std::uintptr_t>(event);
    if(!knownReader(site) || !MacSpeedEditorOperationReader::guiThread() || !eventOnStack(address,slide))return next(event,link);
    auto &local=thread();
    for(auto &window:local.windows)if(window.handle) {
        if(window.event==address && window.link==site)finish(window,true);
        else T::broker().cancel(window.handle,"native-stop-consumer-reentered");
    }
    ReadScope scope{address,site,0,local.read};local.read=&scope;
    struct Exit {Thread &local;ReadScope &scope;~Exit(){local.read=scope.previous;}} exit{local,scope};
    int result=0;
    try {result=next(event,link);}catch(...) {
        if(scope.popped)T::broker().consumerFinished(scope.popped,false);throw;
    }
    if(scope.popped) {
        int selector=0,value=0;
        if(!MacNativeImageVerification::copyMemory(address+0x54,&selector,sizeof(selector)) ||
           !MacNativeImageVerification::copyMemory(address+0x58,&value,sizeof(value)) || selector!=605 || value) {
            T::broker().consumerFinished(scope.popped,false);return result;
        }
        for(auto &window:local.windows)if(!window.handle) {window={scope.popped,address,site};return result;}
        T::broker().consumerFinished(scope.popped,false);
    }
    return result;
}
inline int unlock(void *lock,std::uintptr_t link,MacSpeedEditorNativeConsumer::UnlockAt next) {
    const auto slide=state().slide.load(std::memory_order_relaxed);
    if(reinterpret_cast<std::uintptr_t>(lock)==slide+0x11dd35660ULL && MacSpeedEditorOperationReader::guiThread())
        for(auto &window:thread().windows)if(window.handle && window.link==0x102d061b4ULL)
            finish(window,link-slide==0x102d12470ULL);
    return next(lock,link);
}
inline void queued(T::Handle handle,std::uintptr_t owner,std::uintptr_t node) noexcept {T::broker().queued(handle,owner,node);}
inline void failed(T::Handle handle,const char *reason) noexcept {T::broker().cancel(handle,reason);}
inline void removed(std::uintptr_t node,std::uintptr_t owner,N::Removal why,int *selector,int *value) noexcept {
    auto &local=thread();auto *scope=local.read;bool room=false;
    for(const auto &window:local.windows)if(!window.handle){room=true;break;}
    const bool admitted=scope && !scope->previous && !scope->popped && room && MacSpeedEditorOperationReader::guiThread() &&
        reinterpret_cast<std::uintptr_t>(selector)==scope->event+0x54 && reinterpret_cast<std::uintptr_t>(value)==scope->event+0x58;
    const auto handle=T::broker().removed(node,owner,why,selector,value,admitted);
    if(handle && scope)scope->popped=handle;
}
inline void posted(const Frame &frame,N::Read readMemory=MacNativeImageVerification::copyMemory) noexcept {
    const auto slide=state().slide.load(std::memory_order_relaxed),site=frame.link-slide;
    std::uintptr_t inputEvent=0,readLink=0;
    if(site==0x102d077c0ULL){inputEvent=frame.frame-0xe8;readLink=0x102d061b4ULL;}
    else if(site==0x102d03074ULL){inputEvent=frame.frame-0xb8;readLink=0x102d02f00ULL;}
    else return;
    if(!MacSpeedEditorOperationReader::guiThread())return;
    for(const auto &window:thread().windows)if(window.handle && window.event==inputEvent && window.link==readLink) {
        std::uintptr_t vptr=0;std::uint16_t type=0;int selector=0,value=0,flag=0;
        const auto event=frame.arguments[1];
        if(!frame.arguments[0] || !event || frame.arguments[2] || !readMemory ||
           !readMemory(event,&vptr,sizeof(vptr)) || vptr!=slide+0x11d3d5038ULL ||
           !readMemory(event+0x10,&type,sizeof(type)) || type!=1000 ||
           !readMemory(event+0x14,&selector,sizeof(selector)) || selector!=605 ||
           !readMemory(event+0x18,&value,sizeof(value)) || value ||
           !readMemory(event+0x1c,&flag,sizeof(flag)) || flag!=1 ||
           !T::broker().posted(window.handle,frame.arguments[0],event))
            T::broker().cancel(window.handle,"native-stop-event-provenance-unverified");
        return;
    }
}
inline void customEvent(QObject *receiver,QEvent *event,CustomEvent original) {
    const auto dispatch=T::broker().dispatch(reinterpret_cast<std::uintptr_t>(receiver),reinterpret_cast<std::uintptr_t>(event));
    if(!dispatch.handle){original(receiver,event);return;}
    if(!dispatch.invoke){T::broker().dispatched(dispatch.handle,false);return;}
    try {original(receiver,event);}catch(...) {T::broker().dispatched(dispatch.handle,false);throw;}
    T::broker().dispatched(dispatch.handle,true);
}
inline bool install() {
    static const N::Observer nodes{queued,failed,removed};
    static const MacSpeedEditorNativeConsumer::Subscriber consumer{read,nullptr,unlock};
    return N::installObserver(&nodes) && MacSpeedEditorNativeConsumer::installProtocol(&consumer);
}
}
extern "C" __attribute__((noinline)) inline void OpenGateSpeedEditorTransportCustom(QObject *receiver,QEvent *event) {
    using namespace Unbound::MacSpeedEditorNativeTransportDispatch;
    customEvent(receiver,event,reinterpret_cast<CustomEvent>(state().customEvent.load(std::memory_order_acquire)));
}
extern "C" __attribute__((noinline)) inline void OpenGateSpeedEditorTransportEventDestroy(void *event) {
    using namespace Unbound::MacSpeedEditorNativeTransportDispatch;
    T::broker().eventDestroyed(reinterpret_cast<std::uintptr_t>(event));
    reinterpret_cast<Destroy>(state().eventDestroy.load(std::memory_order_acquire))(event);
}
extern "C" __attribute__((noinline)) inline void OpenGateSpeedEditorTransportEventDelete(void *event) {
    using namespace Unbound::MacSpeedEditorNativeTransportDispatch;
    T::broker().eventDestroyed(reinterpret_cast<std::uintptr_t>(event));
    reinterpret_cast<Destroy>(state().eventDelete.load(std::memory_order_acquire))(event);
}
extern "C" __attribute__((noinline)) inline void OpenGateSpeedEditorTransportOwnerDestroy(void *owner) {
    using namespace Unbound::MacSpeedEditorNativeTransportDispatch;
    T::broker().ownerDestroyed(reinterpret_cast<std::uintptr_t>(owner));
    reinterpret_cast<Destroy>(state().ownerDestroy.load(std::memory_order_acquire))(owner);
}
extern "C" __attribute__((noinline)) inline void OpenGateSpeedEditorTransportOwnerDelete(void *owner) {
    using namespace Unbound::MacSpeedEditorNativeTransportDispatch;
    T::broker().ownerDestroyed(reinterpret_cast<std::uintptr_t>(owner));
    reinterpret_cast<Destroy>(state().ownerDelete.load(std::memory_order_acquire))(owner);
}
#if defined(__aarch64__)
extern "C" __attribute__((used,noinline)) inline std::uintptr_t OpenGateSpeedEditorObserveTransportPost(const Unbound::MacSpeedEditorNativeFrame::Frame *frame) noexcept {
    using namespace Unbound::MacSpeedEditorNativeTransportDispatch;
    posted(*frame);return state().post.load(std::memory_order_acquire);
}
extern "C" __attribute__((naked,used,noinline)) inline void OpenGateSpeedEditorTransportPost(QObject *,QEvent *,int) {
    OPENGATE_SPEED_EDITOR_NATIVE_FAST_FRAME(OpenGateSpeedEditorTransportPostFastPass,OpenGateSpeedEditorObserveTransportPost)
}
#endif
