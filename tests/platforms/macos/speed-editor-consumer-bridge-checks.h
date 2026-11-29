// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/speededitornativeconsumer.h"
#include <cassert>

namespace ConsumerBridgeChecks {
using namespace Unbound::MacSpeedEditorNativeConsumer;
inline int reads=0,pops=0,unlocks=0;
inline int read(void *event,std::uintptr_t link,ReaderAt next) {
    ++reads;return next(event,link);
}
inline int pop(void *owner,int *selector,int *value,std::uintptr_t link,PopAt next) {
    ++pops;return next(owner,selector,value,link);
}
inline int unlock(void *lock,std::uintptr_t link,UnlockAt next) {
    ++unlocks;return next(lock,link);
}
inline void install() {
    static const Subscriber protocol{&read,&pop,&unlock};
    static const Subscriber competing{};
    assert(installProtocol(&protocol) && installProtocol(&protocol));
    assert(!installProtocol(&competing));
    // Independent subscribers cannot evict the capture observer either.
    assert(!installObserver(&competing));
}
inline void forwarded(int nativeReads,int nativePops,int nativeUnlocks) {
    assert(reads==nativeReads && pops==nativePops && unlocks==nativeUnlocks);
}
}
