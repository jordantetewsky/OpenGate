// SPDX-License-Identifier: MIT
#pragma once
#include <atomic>
#include <cstdint>

namespace Unbound::MacSpeedEditorNativeConsumer {
// One forwarding chain for native queue reads, pops and consumer completion.
// Subscribers own their observations/protocol; this bridge owns no input state.
using Reader=int (*)(void *);
using Pop=int (*)(void *,int *,int *);
using Unlock=int (*)(void *);
using ReaderAt=int (*)(void *,std::uintptr_t);
using PopAt=int (*)(void *,int *,int *,std::uintptr_t);
using UnlockAt=int (*)(void *,std::uintptr_t);
struct Subscriber {
    int (*read)(void *,std::uintptr_t,ReaderAt)=nullptr;
    int (*pop)(void *,int *,int *,std::uintptr_t,PopAt)=nullptr;
    int (*unlock)(void *,std::uintptr_t,UnlockAt)=nullptr;
};
struct State {
    std::atomic<std::uintptr_t> slide{0},reader{0},pop{0},unlock{0};
    std::atomic<const Subscriber *> observer{nullptr},protocol{nullptr};
};
inline State &state(){static auto *value=new State;return *value;}
// Subscriber tables and callback code have process lifetime. A capture can be
// disabled without removing another subscriber or changing forwarding targets.
inline bool install(std::atomic<const Subscriber *> &slot,const Subscriber *next) {
    if(!next)return false;
    const Subscriber *empty=nullptr;
    return slot.compare_exchange_strong(empty,next) || empty==next;
}
inline bool installObserver(const Subscriber *next){return install(state().observer,next);}
inline bool installProtocol(const Subscriber *next){return install(state().protocol,next);}
inline int originalRead(void *event,std::uintptr_t) {
    return reinterpret_cast<Reader>(state().reader.load(std::memory_order_acquire))(event);
}
inline int originalPop(void *owner,int *selector,int *value,std::uintptr_t) {
    return reinterpret_cast<Pop>(state().pop.load(std::memory_order_acquire))(owner,selector,value);
}
inline int originalUnlock(void *lock,std::uintptr_t) {
    return reinterpret_cast<Unlock>(state().unlock.load(std::memory_order_acquire))(lock);
}
inline int observedRead(void *event,std::uintptr_t link) {
    const auto subscriber=state().observer.load(std::memory_order_acquire);
    return subscriber && subscriber->read?subscriber->read(event,link,originalRead):originalRead(event,link);
}
inline int observedPop(void *owner,int *selector,int *value,std::uintptr_t link) {
    const auto subscriber=state().observer.load(std::memory_order_acquire);
    return subscriber && subscriber->pop?subscriber->pop(owner,selector,value,link,originalPop):originalPop(owner,selector,value,link);
}
inline int observedUnlock(void *lock,std::uintptr_t link) {
    const auto subscriber=state().observer.load(std::memory_order_acquire);
    return subscriber && subscriber->unlock?subscriber->unlock(lock,link,originalUnlock):originalUnlock(lock,link);
}
inline int read(void *event,std::uintptr_t link) {
    const auto subscriber=state().protocol.load(std::memory_order_acquire);
    return subscriber && subscriber->read?subscriber->read(event,link,observedRead):observedRead(event,link);
}
inline int pop(void *owner,int *selector,int *value,std::uintptr_t link) {
    const auto subscriber=state().protocol.load(std::memory_order_acquire);
    return subscriber && subscriber->pop?subscriber->pop(owner,selector,value,link,observedPop):observedPop(owner,selector,value,link);
}
inline int unlock(void *lock,std::uintptr_t link) {
    const auto subscriber=state().protocol.load(std::memory_order_acquire);
    return subscriber && subscriber->unlock?subscriber->unlock(lock,link,observedUnlock):observedUnlock(lock,link);
}
}
inline int OpenGateSpeedEditorOperationReadAt(void *event,std::uintptr_t link) {
    return Unbound::MacSpeedEditorNativeConsumer::read(event,link);
}
inline int OpenGateSpeedEditorOperationPopAt(void *owner,int *selector,int *value,std::uintptr_t link) {
    return Unbound::MacSpeedEditorNativeConsumer::pop(owner,selector,value,link);
}
inline int OpenGateSpeedEditorOperationUnlockAt(void *lock,std::uintptr_t link) {
    return Unbound::MacSpeedEditorNativeConsumer::unlock(lock,link);
}
extern "C" __attribute__((noinline)) inline int OpenGateSpeedEditorOperationRead(void *event) {
    return OpenGateSpeedEditorOperationReadAt(event,reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
extern "C" __attribute__((noinline)) inline int OpenGateSpeedEditorOperationPop(void *owner,int *selector,int *value) {
    return OpenGateSpeedEditorOperationPopAt(owner,selector,value,reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
extern "C" __attribute__((noinline)) inline int OpenGateSpeedEditorOperationUnlock(void *lock) {
    return OpenGateSpeedEditorOperationUnlockAt(lock,reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
