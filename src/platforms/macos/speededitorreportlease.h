// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "speededitornativereports.h"
#include <dlfcn.h>
#include <cstring>

namespace Unbound {
// Leases only Resolve's HID-report registration import. New native registrations
// install a passive forwarding callback; existing device callbacks are untouched.
class SpeedEditorReportLease {
public:
    struct Admission {
        bool ok=false;const char *reason="unsupported-architecture";
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;kern_return_t error=KERN_SUCCESS;
    };
    ~SpeedEditorReportLease() {if(pending())release();}
    Admission acquire();
    NativePointerLease::Result release() {MacSpeedEditorReports::disarm();return lease.release();}
    bool pending() const {return lease.hasLease() || lease.needsProtectionRepair();}
    static bool matches(IOHIDDeviceRef device,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context,std::uintptr_t caller) {
        using namespace MacSpeedEditorReports;
        const auto slide=state().slide.load(std::memory_order_relaxed),object=reinterpret_cast<std::uintptr_t>(context);
        if(!state().armed.load(std::memory_order_acquire) || caller!=slide+0x1009afb94ULL ||
           reinterpret_cast<std::uintptr_t>(callback)!=slide+0x1009b7a84ULL ||
           size!=128 || reinterpret_cast<std::uintptr_t>(buffer)!=object+0x320)return false;
        std::uintptr_t vptr=0,hid=0;int vendor=0,product=0;unsigned char closing=1;
        return read(object,vptr) && vptr==slide+0x11d2e94e8ULL &&
            read(object+0x318,hid) && hid==reinterpret_cast<std::uintptr_t>(device) &&
            read(object+0x2dc,vendor) && vendor==0x1edb && read(object+0x2e0,product) && product==0xda0e &&
            read(object+0x288,closing) && !closing;
    }
    static void registration(IOHIDDeviceRef device,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context,std::uintptr_t caller) {
        using namespace MacSpeedEditorReports;
        const bool observe=matches(device,buffer,size,callback,context,caller);
        const auto original=state().originalRegister.load(std::memory_order_acquire);
        using Register=void (*)(IOHIDDeviceRef,unsigned char *,CFIndex,IOHIDReportCallback,void *);
        reinterpret_cast<Register>(original)(device,buffer,size,observe?&OpenGateSpeedEditorRawReport:callback,context);
        if(observe)state().registrations.fetch_add(1,std::memory_order_release);
    }
private:
    NativePointerLease lease;
    template<class T> static bool read(std::uintptr_t address,T &value) {return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));}
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x1009afb5cULL,64,"a91f7513b407cd6fab9bac16d0b197ad9b87ebc10dc1806d5369dfd229b3175f"},
            {0x1009b7a84ULL,12,"fd66cf2ce4a1b053e29174dcd32744bd45c783fd64f91945aef54c823d3949d6"},
            {0x108526144ULL,12,"b0ce45d3d53b34ab5a508f95602ae2f8502c7e36a03eff514ee6eee48b4a0a1d"}};
        for(const auto &range:ranges) {
            QByteArray code(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,code.data(),code.size()) ||
               QCryptographicHash::hash(code,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
} // namespace Unbound
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRegisterReport(
        IOHIDDeviceRef device,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context) {
    Unbound::SpeedEditorReportLease::registration(device,buffer,size,callback,context,
        reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
namespace Unbound {
inline SpeedEditorReportLease::Admission SpeedEditorReportLease::acquire() {
#if defined(__aarch64__)
    using namespace MacSpeedEditorReports;
    if(pending())return {false,"report-registration-lease-already-pending"};
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return {false,image.status};
    if(!codeMatches(image.slide))return {false,"report-registration-loaded-code-mismatch"};
    const auto original=dlsym(RTLD_DEFAULT,"IOHIDDeviceRegisterInputReportCallback");
    Dl_info imported{};
    if(!original || !dladdr(original,&imported) || !imported.dli_fname || !std::strstr(imported.dli_fname,"/IOKit.framework/"))
        return {false,"report-registration-import-unverified"};
    Dl_info own{};
    if(!dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorRawReport),&own) || !own.dli_fname ||
       !dlopen(own.dli_fname,RTLD_NOW|RTLD_NODELETE))return {false,"report-callback-code-cannot-be-pinned"};
    auto &s=state();bool expected=false;
    if(!s.claimed.compare_exchange_strong(expected,true))return {false,"one-raw-report-capture-per-resolve-launch"};
    s.slide.store(image.slide,std::memory_order_relaxed);
    s.originalRegister.store(reinterpret_cast<std::uintptr_t>(original),std::memory_order_release);
    s.originalCallback.store(image.slide+0x1009b7a84ULL,std::memory_order_release);
    const auto result=lease.acquire(image.slide+0x11d293790ULL,reinterpret_cast<std::uintptr_t>(original),
        reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRegisterReport));
    if(!result.ok())return {false,"report-registration-lease-failed",result.status,result.error};
    return {true,"awaiting-new-native-speed-editor-registration",result.status,result.error};
#else
    return {};
#endif
}
} // namespace Unbound
