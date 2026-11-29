// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativedeviceaccess.h"
#include "speededitornativemodeintent.h"
#include <CoreFoundation/CoreFoundation.h>
#include <cmath>
#include <functional>
#include <utility>
#include <optional>

namespace Unbound {
// Guarded wheel calibration/mode access only. The broker supplies a live callback
// registration, pins its lifetime, and owns override/restore and transition policy.
// Call only before/after the original HID callback, never from inside a native
// key handler: its device lock is non-recursive. No private pointer is retained.
class SpeedEditorNativeWheelMode {
public:
    using Address=std::uintptr_t;
    struct Snapshot {
        Address hid=0;std::uint64_t pressedCount=0;int mode=0,heldKind=0;
        double jogScale=0;const char *reason="";
        bool scrollAlternate=false;
        MacSpeedEditorNativeModeIntent::Snapshot intent;
        bool ok() const {return !*reason;}
    };
    struct Result {bool ok=false,changed=false;Snapshot snapshot;const char *reason="";};
    struct Port:SpeedEditorNativeDeviceAccess::Port {
        std::function<void(Address,int)> setMode;
        std::function<void(Address)> notifyJog;
    };
    SpeedEditorNativeWheelMode(Address slide,Port port):slide(slide),port(std::move(port)) {}
    Snapshot snapshot(Address device,Address expectedHid) const {
        const auto reason=preflight(device,expectedHid);
        if(*reason)return failed(reason);
        Lock lock(port,device+0x30);
        if(!lock.held)return failed("native-wheel-lock-unavailable");
        return capture(device,expectedHid);
    }
    Result requestMode(Address device,Address expectedHid,int target,
            std::optional<bool> exactAlternate={},const Snapshot *expected=nullptr) const {
        // Native modes 0..4 are observable; restoration to unknown/initial0 is
        // deliberately not inferred. Equal mode3 must not invoke its toggle.
        if(target<1 || target>4)return {false,false,{},"native-wheel-mode-invalid"};
        const auto reason=preflight(device,expectedHid);
        if(*reason)return {false,false,{},reason};
        Lock lock(port,device+0x30);
        if(!lock.held)return {false,false,{},"native-wheel-lock-unavailable"};
        auto before=capture(device,expectedHid);
        if(!before.ok())return {false,false,before,before.reason};
        if(expected && (before.mode!=expected->mode || before.scrollAlternate!=expected->scrollAlternate ||
           before.intent.generation!=expected->intent.generation || before.intent.revision!=expected->intent.revision))
            return {false,false,before,"native-wheel-state-changed"};
        if(before.pressedCount || before.heldKind)return {false,false,before,"native-wheel-operation-active"};
        if(exactAlternate.value_or(false) && target!=3)return {false,false,before,"native-wheel-alternate-mode-invalid"};
        if(before.mode==target && (!exactAlternate || before.scrollAlternate==*exactAlternate))return {true,false,before,""};
        unsigned char slow=0;
        if(!read(slide+0x11df74450ULL,slow))return {false,false,before,"native-wheel-delay-unreadable"};
        if(slow)return {false,false,before,"native-wheel-slow-delay-active"};
        // The injected/live port fixes the third argument to zero: selector605
        // and all timeline command dispatch in the setter are skipped.
        if(before.mode!=target)port.setMode(device,target);
        auto after=capture(device,expectedHid);
        if(!after.ok())return {false,false,after,after.reason};
        if(after.mode!=target)return {false,false,after,"native-wheel-mode-write-failed"};
        // Repeating native Scroll is its real alternate-mode toggle. Restore
        // only when readback differs; never synthesize its private flag.
        if(exactAlternate && after.scrollAlternate!=*exactAlternate) {
            port.setMode(device,target);after=capture(device,expectedHid);
            if(!after.ok())return {false,false,after,after.reason};
            if(after.mode!=target || after.scrollAlternate!=*exactAlternate)
                return {false,false,after,"native-wheel-alternate-write-failed"};
        }
        return {true,true,after,""};
    }
    // Original Native outcomes request the real notify=true JOG semantics,
    // including selector605 even when relative mode was already established by
    // a temporary override. The caller brackets this call for queue correlation.
    Result requestNativeJog(Address device,Address expectedHid,const MacSpeedEditorNativeModeIntent::Snapshot *expected=nullptr) const {
        const auto reason=preflight(device,expectedHid);
        if(*reason)return {false,false,{},reason};
        if(!port.notifyJog)return {false,false,{},"native-jog-notification-unavailable"};
        Lock lock(port,device+0x30);
        if(!lock.held)return {false,false,{},"native-wheel-lock-unavailable"};
        const auto before=capture(device,expectedHid);
        if(!before.ok())return {false,false,before,before.reason};
        if(expected && (before.intent.generation!=expected->generation || before.intent.revision!=expected->revision ||
           before.mode!=1 || before.scrollAlternate))return {false,false,before,"native-source-mode-retired"};
        if(before.pressedCount || before.heldKind)return {false,false,before,"native-wheel-operation-active"};
        unsigned char slow=0;
        if(!read(slide+0x11df74450ULL,slow))return {false,false,before,"native-wheel-delay-unreadable"};
        if(slow)return {false,false,before,"native-wheel-slow-delay-active"};
        port.notifyJog(device);
        const auto after=capture(device,expectedHid);
        if(!after.ok())return {false,false,after,after.reason};
        if(after.mode!=1)return {false,false,after,"native-wheel-mode-write-failed"};
        return {true,before.mode!=1,after,""};
    }
    static const SpeedEditorNativeWheelMode &native() {
        static const auto access=[] {
            const auto &image=MacNativeImageVerification::supportedImage();
            Port nativePort;
#if defined(__aarch64__)
            if(image.valid) {
                const auto base=image.slide;
                SpeedEditorNativeDeviceAccess::nativePort(nativePort,base);
                nativePort.verifiedCode=[base] {static const bool valid=codeMatches(base);return valid;};
                nativePort.setMode=[base](Address device,int mode) {reinterpret_cast<void (*)(void *,int,bool)>(base+0x1009b2240ULL)(reinterpret_cast<void *>(device),mode,false);};
                nativePort.notifyJog=[base](Address device) {reinterpret_cast<void (*)(void *,int,bool)>(base+0x1009b2240ULL)(reinterpret_cast<void *>(device),1,true);};
            }
#endif
            return SpeedEditorNativeWheelMode(image.slide,std::move(nativePort));
        }();
        return access;
    }
private:
    using DeviceAccess=SpeedEditorNativeDeviceAccess;
    using Lock=DeviceAccess::Lock;
    Address slide;Port port;
    template<class T>bool read(Address address,T &value)const{return port.read && port.read(address,&value,sizeof(value));}
    static Snapshot failed(const char *reason){Snapshot result;result.reason=reason;return result;}
    const char *preflight(Address device,Address expectedHid)const {
        if(!port.setMode)return "native-wheel-code-unverified";
        return DeviceAccess(slide,port).preflight(device,expectedHid);
    }
    const char *identity(Address device,Address expectedHid)const{return DeviceAccess(slide,port).identity(device,expectedHid);}
    Snapshot capture(Address device,Address expectedHid) const {
        const auto reason=identity(device,expectedHid);if(*reason)return failed(reason);
        Snapshot result;result.hid=expectedHid;
        unsigned char alternate=0;
        if(!read(device+0x90,result.mode) || !read(device+0xa8,result.jogScale) ||
           !read(device+0x88,result.pressedCount) || !read(device+0xa0,result.heldKind) ||
           !read(device+0xc0,alternate))return failed("native-wheel-state-unreadable");
        if(result.mode<0 || result.mode>4 || !std::isfinite(result.jogScale) || result.jogScale<=0 ||
           result.pressedCount>43 || result.heldKind<0 || result.heldKind>25 || alternate>1)return failed("native-wheel-state-invalid");
        result.scrollAlternate=alternate!=0;result.intent=MacSpeedEditorNativeModeIntent::capture(device);
        return result;
    }
    static bool codeMatches(Address base) {
        struct Range {Address address;int size;const char *hash;};
        const Range ranges[]{
            // Native dispatch rejects wheel records whose absolute/relative
            // flag does not match its current mode, including queued transitions.
            {0x1009b0750ULL,44,"7cba84d976a144ba8994b15a34c4a8961ffb322ab9c48cf091f5939ea0f0c727"},
            {0x1009b2240ULL,464,"ffc610ca966b4f8d602e6a4b192d787b226e771e368a2e11d5767ce85259a53a"},
            {0x1009afba0ULL,176,"1973ad3c8420e501ba2c6eeab85ea69b280ceacd6bc6c551b7ef6710d76e0830"},
            {0x1009a6e1cULL,100,"2fca014d5e7921bbb7377d1672189c55f3a77be02b760f92358d203476cd0808"},
            {0x1009b4714ULL,252,"cfe2294d840798887b308311af13270205c7870112a140cf48e7209cdeb6631b"},
            {0x1009afc50ULL,88,"37e7f826c0d45b5f9ab7ecb8394210aa61347b41d6a16ed65c406c2466c7cd6d"},
            {0x1001081b8ULL,80,"c6af9cb4308e1a64d7ad29cf4dbd5bae8c599861c0249b0bb437f695d5bbb8d7"}};
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(base+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
}
