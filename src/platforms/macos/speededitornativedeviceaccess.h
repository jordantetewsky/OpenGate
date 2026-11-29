// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "speededitornativemutexlease.h"
#include <CoreFoundation/CoreFoundation.h>
#include <functional>

namespace Unbound {
// Borrowed device access only. The report-registration broker pins lifetime;
// callers use this boundary outside original native handlers, whose lock is
// nonrecursive. No device pointer, mode or pressed state is owned here.
class SpeedEditorNativeDeviceAccess {
public:
    using Address=std::uintptr_t;
    struct Port {
        std::function<bool(Address,void *,std::size_t)> read;
        std::function<bool()> verifiedCode;
        std::function<Address()> currentRunLoop;
        std::function<bool(Address)> lock;
        std::function<void(Address)> unlock;
    };
    struct Lock {
        const Port &port;Address address;bool held;
        Lock(const Port &port,Address address):port(port),address(address),held(port.lock(address)) {}
        ~Lock(){if(held)port.unlock(address);}
        Lock(const Lock &)=delete;Lock &operator=(const Lock &)=delete;
    };
    SpeedEditorNativeDeviceAccess(Address slide,const Port &port):slide(slide),port(port) {}
    const char *preflight(Address device,Address expectedHid) const {
        if(!device || !expectedHid || !port.read || !port.verifiedCode || !port.currentRunLoop ||
           !port.lock || !port.unlock || !port.verifiedCode())return "native-wheel-code-unverified";
        if(!manager())return "native-wheel-callback-runloop-unverified";
        Address vptr=0,lockVptr=0,lockEntry=0,unlockEntry=0;
        if(!read(device,vptr) || vptr!=slide+0x11d2e94e8ULL ||
           !read(device+0x30,lockVptr) || lockVptr!=slide+0x11d2b9b40ULL ||
           !read(lockVptr+0x18,lockEntry) || lockEntry!=slide+0x1001081b8ULL ||
           !read(lockVptr+0x20,unlockEntry) || !MacSpeedEditorNativeMutexLease::acceptedUnlock(slide,unlockEntry))
            return "native-wheel-device-lock-unverified";
        return identity(device,expectedHid);
    }
    Address manager()const {
        // Existing native singleton only; inspection never constructs it.
        Address holder=0,value=0,loop=0;unsigned char initialized=0;
        if(!port.currentRunLoop || !read(slide+0x11d2b2db0ULL,holder) || !holder || !read(holder,initialized) || !(initialized&1) ||
           !read(holder+8,value) || !value || !read(value+0xa8,loop) || !loop || loop!=port.currentRunLoop())return 0;
        return value;
    }
    const char *identity(Address device,Address expectedHid) const {
        Address vptr=0,hid=0,modeEntry=0,ledEntry=0;unsigned char closing=0;std::uint32_t vendor=0,product=0;
        if(!read(device,vptr) || vptr!=slide+0x11d2e94e8ULL || !read(device+0x318,hid) || hid!=expectedHid ||
           !read(device+0x288,closing) || closing || !read(device+0x2dc,vendor) || vendor!=0x1edb ||
           !read(device+0x2e0,product) || product!=0xda0e ||
           !read(vptr+0x50,modeEntry) || modeEntry!=slide+0x1009afba0ULL ||
           !read(vptr+0x58,ledEntry) || ledEntry!=slide+0x1009afc50ULL)return "native-wheel-device-unavailable";
        return "";
    }
    static void nativePort([[maybe_unused]] Port &port,[[maybe_unused]] Address slide) {
#if defined(__aarch64__)
        port.read=MacNativeImageVerification::copyMemory;
        port.currentRunLoop=[] {return reinterpret_cast<Address>(CFRunLoopGetCurrent());};
        port.lock=[slide](Address lock) {return reinterpret_cast<bool (*)(void *,bool)>(slide+0x1001081b8ULL)(reinterpret_cast<void *>(lock),true);};
        port.unlock=[slide](Address lock) {reinterpret_cast<void (*)(void *)>(slide+0x1001081ecULL)(reinterpret_cast<void *>(lock));};
#endif
    }
private:
    Address slide;const Port &port;
    template<class T>bool read(Address address,T &value)const{return port.read && port.read(address,&value,sizeof(value));}
};
}
