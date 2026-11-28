// SPDX-License-Identifier: MIT
#pragma once
#include "nativepointerlease.h"
#include "speededitornativereports.h"
#include "speededitornativeadoption.h"
#include <chrono>
#include <dlfcn.h>
#include <cstring>
#include <mutex>

extern "C" void OpenGateSpeedEditorRawReport(void *,IOReturn,void *,IOHIDReportType,std::uint32_t,unsigned char *,CFIndex);
extern "C" void OpenGateSpeedEditorRegisterReport(IOHIDDeviceRef,unsigned char *,CFIndex,IOHIDReportCallback,void *);
extern "C" IOReturn OpenGateSpeedEditorCloseDevice(IOHIDDeviceRef,IOOptionBits);

namespace Unbound {
// Shares one guarded registration import between capture and mapping. Pinned
// registration contexts retain native callback identity across device reuse.
class SpeedEditorReportLease {
public:
    struct Admission {
        bool ok=false;const char *reason="unsupported-architecture";
        NativePointerLease::Status status=NativePointerLease::Status::NoLease;kern_return_t error=KERN_SUCCESS;
    };
    struct Call {
        std::uint64_t generation=0;
        void *context=nullptr;IOHIDDeviceRef device=nullptr;IOReturn result=0;void *sender=nullptr;
        IOHIDReportType type=kIOHIDReportTypeInput;std::uint32_t id=0;
        unsigned char *bytes=nullptr;CFIndex length=0;
    };
    struct Prepared {
        std::array<unsigned char,128> bytes{};CFIndex length=0;bool replace=false;
        std::uint64_t ticket=0;void (*complete)(std::uint64_t,bool) noexcept=nullptr;
        void (*after)(const Call &) noexcept=nullptr;
    };
    using Processor=Prepared (*)(const Call &) noexcept;
    using Lifecycle=void (*)(std::uint64_t,bool) noexcept;
    SpeedEditorReportLease()=default;
    SpeedEditorReportLease(const SpeedEditorReportLease &)=delete;
    SpeedEditorReportLease &operator=(const SpeedEditorReportLease &)=delete;
    ~SpeedEditorReportLease() {if(pending())release();}
    Admission acquire();
    NativePointerLease::Result release() {
        auto &s=broker();std::unique_lock<std::mutex> lock(s.mutex);
        if(owned){owned=false;--s.owners;}
        if(s.owners)return {NativePointerLease::Status::NoLease};
        auto adoption=std::move(s.adoption);
        const auto registration=s.lease.release();
        const auto closing=releaseCloseWhenDrained(s);
        repairPending=s.lease.hasLease() || s.lease.needsProtectionRepair() || s.closeLease.needsProtectionRepair();
        // A running source may consult enabled/registered through this mutex.
        // Retire our task outside it, including the source context destruction.
        lock.unlock();
        if(adoption)adoption->cancel();
        return registration.ok()?closing:registration;
    }
    bool pending() const {return owned || repairPending;}
    static bool installProcessor(Processor process,Lifecycle lifecycle) {
        auto &s=broker();std::lock_guard<std::mutex> lock(s.mutex);
        if(s.process && s.process!=process)return false;
        s.lifecycle=lifecycle;s.process=process;
        // A mapping owner can join after the capture owner wrapped a device.
        if(lifecycle)for(auto &session:s.sessions)if(session.active.load())lifecycle(session.generation,true);
        return true;
    }
    static const char *failure() {return broker().failure.load(std::memory_order_acquire);}
    static bool activeGeneration(std::uint64_t generation) {
        auto &s=broker();
        for(auto &session:s.sessions)if(session.active.load(std::memory_order_acquire) && session.generation==generation) {
            unsigned char closing=1;
            return read(reinterpret_cast<std::uintptr_t>(session.context)+0x288,closing) && !closing &&
                session.active.load(std::memory_order_acquire);
        }
        return false;
    }
    struct Generations {std::array<std::uint64_t,256> values{};std::size_t count=0;};
    static Generations activeGenerations() {
        Generations result;
        for(const auto &session:broker().sessions)if(session.active.load(std::memory_order_acquire))
            result.values[result.count++]=session.generation.load(std::memory_order_acquire);
        return result;
    }
    static std::size_t connections() {
        auto &s=broker();std::size_t count=0;for(auto &session:s.sessions)if(session.active.load())++count;return count;
    }
    static bool requestExistingDevices(bool immediate=false) {
        auto &s=broker();std::shared_ptr<SpeedEditorNativeAdoption> adoption;
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            if(!s.owners)return false;
            const auto now=std::chrono::steady_clock::now();
            if(!immediate && now<s.nextAdoption)return true;
            s.nextAdoption=now+std::chrono::milliseconds(250);
            if(!s.adoption) {
                const auto &image=MacNativeImageVerification::supportedImage();if(!image.valid)return false;
                s.adoption=std::make_shared<SpeedEditorNativeAdoption>(image.slide,SpeedEditorNativeAdoption::nativePort(image.slide,
                    [] {auto &b=broker();std::lock_guard<std::mutex> guard(b.mutex);return b.owners!=0;},
                    [](std::uintptr_t device,std::uintptr_t hid) {
                        auto &b=broker();std::lock_guard<std::mutex> guard(b.mutex);
                        for(const auto &session:b.sessions)if(session.active.load() &&
                            reinterpret_cast<std::uintptr_t>(session.context)==device && reinterpret_cast<std::uintptr_t>(session.device)==hid)return true;
                        return false;
                    }));
            }
            adoption=s.adoption;
        }
        return adoption->request();
    }
    static bool matches(IOHIDDeviceRef device,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context,std::uintptr_t caller) {
        const auto slide=MacSpeedEditorReports::state().slide.load(std::memory_order_relaxed),object=reinterpret_cast<std::uintptr_t>(context);
        if(caller!=slide+0x1009afb94ULL || reinterpret_cast<std::uintptr_t>(callback)!=slide+0x1009b7a84ULL ||
           size!=128 || reinterpret_cast<std::uintptr_t>(buffer)!=object+0x320)return false;
        std::uintptr_t vptr=0,hid=0;int vendor=0,product=0;unsigned char closing=1;
        return read(object,vptr) && vptr==slide+0x11d2e94e8ULL && read(object+0x318,hid) && hid==reinterpret_cast<std::uintptr_t>(device) &&
            read(object+0x2dc,vendor) && vendor==0x1edb && read(object+0x2e0,product) && product==0xda0e &&
            read(object+0x288,closing) && !closing;
    }
    static void registration(IOHIDDeviceRef device,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context,std::uintptr_t caller) {
        auto &s=broker();Session *session=nullptr;
        std::array<Session *,256> retired{};std::size_t retiredCount=0;
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            // Unregister, replacement and address reuse retire old generations;
            // their immutable contexts remain valid for already queued callbacks.
            for(auto &previous:s.sessions)if(previous.active.load() && previous.device==device && previous.context==context) {
                previous.active=false;if(const auto lifecycle=s.lifecycle.load())lifecycle(previous.generation,false);
                retired[retiredCount++]=&previous;
            }
            if(s.owners && matches(device,buffer,size,callback,context,caller)) {
                if(s.used==s.sessions.size())s.failure="report-registration-capacity-exceeded";
                else {
                    session=&s.sessions[s.used++];
                    session->device=device;session->context=context;session->callback=callback;s.lifetimeGuard=true;
                    session->generation.store(s.used,std::memory_order_release);
                    session->active.store(true,std::memory_order_release);
                    if(const auto lifecycle=s.lifecycle.load())lifecycle(session->generation,true);
                }
            }
        }
        const auto original=MacSpeedEditorReports::state().originalRegister.load(std::memory_order_acquire);
        using Register=void (*)(IOHIDDeviceRef,unsigned char *,CFIndex,IOHIDReportCallback,void *);
        const auto registerReport=reinterpret_cast<Register>(original);
        // IOKit stores a SET of callbacks keyed by context, not one replaceable
        // callback. Late adoption must remove Resolve's original-context entry;
        // otherwise both paths receive the physical press before filtering.
        // Removing a callback does not cancel an already copied delivery snapshot:
        // retired immutable contexts remain pinned and reject those late calls.
        for(std::size_t i=0;i<retiredCount;++i)registerReport(device,buffer,size,nullptr,retired[i]);
        if(session)registerReport(device,buffer,size,nullptr,context);
        registerReport(device,buffer,size,session?&OpenGateSpeedEditorRawReport:callback,session?session:context);
        if(session)MacSpeedEditorReports::state().registrations.fetch_add(1,std::memory_order_release);
    }
    static IOReturn close(IOHIDDeviceRef device,IOOptionBits options) {
        auto &s=broker();std::array<Session *,256> retired{};std::size_t count=0;
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            for(auto &session:s.sessions)if(session.generation && session.device==device) {
                const bool wasActive=session.active.exchange(false);retired[count++]=&session;
                if(wasActive)if(const auto lifecycle=s.lifecycle.load())lifecycle(session.generation,false);
            }
        }
        // Wait for callbacks already inside the native body, without retaining
        // the broker lock. Later callbacks see retired and never touch context.
        for(std::size_t i=0;i<count;++i){std::lock_guard<std::recursive_mutex> drain(retired[i]->delivery);}
        const auto result=reinterpret_cast<IOReturn (*)(IOHIDDeviceRef,IOOptionBits)>(s.originalClose.load())(device,options);
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            if(!s.owners && !releaseCloseWhenDrained(s).ok())s.failure="report-close-restoration-pending";
        }
        return result;
    }
    static void report(void *opaque,IOReturn result,void *sender,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) {
        auto &s=broker();Session *session=nullptr;
        // Contexts are permanent bounded slots; matching never dereferences an
        // arbitrary caller's pointer or reuses a retired identity.
        for(auto &candidate:s.sessions)if(opaque==&candidate && candidate.generation.load(std::memory_order_acquire)){session=&candidate;break;}
        if(!session)return; // Only immutable contexts published by this broker are callable.
        const auto callback=session->callback;
        const auto context=session->context;
        MacSpeedEditorReports::record(context,result,type,id,bytes,length);
        std::lock_guard<std::recursive_mutex> serial(session->delivery);
        if(!session->active.load(std::memory_order_acquire))return;
        unsigned char closing=1;
        if(!read(reinterpret_cast<std::uintptr_t>(context)+0x288,closing) || closing) {
            session->active=false;if(const auto lifecycle=s.lifecycle.load())lifecycle(session->generation,false);return;
        }
        const auto processor=s.process.load(std::memory_order_acquire);
        Prepared prepared;
        const Call call{session->generation,context,session->device,result,sender,type,id,bytes,length};
        if(processor)prepared=processor(call);
        try {
            callback(context,result,sender,type,id,prepared.replace?prepared.bytes.data():bytes,prepared.replace?prepared.length:length);
        } catch(...) {
            if(prepared.complete)prepared.complete(prepared.ticket,false);
            throw;
        }
        if(prepared.after && session->active.load(std::memory_order_acquire))prepared.after(call);
        if(prepared.complete)prepared.complete(prepared.ticket,true);
    }
private:
    friend class SpeedEditorReportRoutingTests;
    friend class SpeedEditorNativeReportTests;
    struct Session {
        std::atomic<std::uint64_t> generation{0};IOHIDDeviceRef device=nullptr;void *context=nullptr;IOHIDReportCallback callback=nullptr;
        std::atomic<bool> active{false};std::recursive_mutex delivery;
    };
    struct Broker {
        std::mutex mutex;NativePointerLease lease,closeLease;std::size_t owners=0,used=0;bool lifetimeGuard=false;
        std::array<Session,256> sessions;
        std::atomic<Processor> process{nullptr};std::atomic<Lifecycle> lifecycle{nullptr};
        std::atomic<std::uintptr_t> originalClose{0};
        std::atomic<const char *> failure{""};
        std::shared_ptr<SpeedEditorNativeAdoption> adoption;
        std::chrono::steady_clock::time_point nextAdoption{};
    };
    static Broker &broker() {static auto *value=new Broker;return *value;}
    static NativePointerLease::Result releaseCloseWhenDrained(Broker &s) {
        // Registration restoration cannot remove callbacks already owned by HID.
        // Once published, wrapper contexts and their close guard remain pinned for
        // process lifetime. Full plugin unload is intentionally unsupported.
        if(s.lifetimeGuard)return {NativePointerLease::Status::NoLease};
        return s.closeLease.release();
    }
    bool owned=false,repairPending=false;
    template<class T> static bool read(std::uintptr_t address,T &value) {return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));}
    static bool codeMatches(std::uintptr_t slide) {
        struct Range {std::uintptr_t address;int size;const char *hash;};
        const Range ranges[]{
            {0x1009afb5cULL,64,"a91f7513b407cd6fab9bac16d0b197ad9b87ebc10dc1806d5369dfd229b3175f"},
            {0x1009b7a84ULL,12,"fd66cf2ce4a1b053e29174dcd32744bd45c783fd64f91945aef54c823d3949d6"},
            {0x1009af6c4ULL,376,"25293d492eb61914b93f890f5d3ab16e40c91a53a884bf21a01d4b967bc711ba"},
            {0x108526144ULL,12,"b0ce45d3d53b34ab5a508f95602ae2f8502c7e36a03eff514ee6eee48b4a0a1d"}};
        for(const auto &range:ranges) {
            QByteArray code(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(slide+range.address,code.data(),code.size()) ||
               QCryptographicHash::hash(code,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
}
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRawReport(
        void *context,IOReturn result,void *sender,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) {
    Unbound::SpeedEditorReportLease::report(context,result,sender,type,id,bytes,length);
}
extern "C" __attribute__((used,noinline)) inline void OpenGateSpeedEditorRegisterReport(
        IOHIDDeviceRef device,unsigned char *buffer,CFIndex size,IOHIDReportCallback callback,void *context) {
    Unbound::SpeedEditorReportLease::registration(device,buffer,size,callback,context,
        reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
extern "C" __attribute__((used,noinline)) inline IOReturn OpenGateSpeedEditorCloseDevice(IOHIDDeviceRef device,IOOptionBits options) {
    return Unbound::SpeedEditorReportLease::close(device,options);
}
namespace Unbound {
inline SpeedEditorReportLease::Admission SpeedEditorReportLease::acquire() {
#if defined(__aarch64__)
    auto &s=broker();std::unique_lock<std::mutex> lock(s.mutex);
    if(owned){lock.unlock();requestExistingDevices(true);return {true,"shared-report-registration-owned"};}
    if(s.owners){++s.owners;owned=true;lock.unlock();requestExistingDevices(true);return {true,"shared-report-registration-owned"};}
    if(s.lease.hasLease() || s.lease.needsProtectionRepair() || s.closeLease.needsProtectionRepair())return {false,"report-registration-restoration-pending"};
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return {false,image.status};
    if(!codeMatches(image.slide))return {false,"report-registration-loaded-code-mismatch"};
    const auto original=dlsym(RTLD_DEFAULT,"IOHIDDeviceRegisterInputReportCallback");
    Dl_info imported{};
    if(!original || !dladdr(original,&imported) || !imported.dli_fname || !std::strstr(imported.dli_fname,"/IOKit.framework/"))
        return {false,"report-registration-import-unverified"};
    const auto originalClose=dlsym(RTLD_DEFAULT,"IOHIDDeviceClose");Dl_info closeImport{};
    if(!originalClose || !dladdr(originalClose,&closeImport) || !closeImport.dli_fname || !std::strstr(closeImport.dli_fname,"/IOKit.framework/"))
        return {false,"report-close-import-unverified"};
    Dl_info own{};
    if(!dladdr(reinterpret_cast<void *>(&OpenGateSpeedEditorRawReport),&own) || !own.dli_fname ||
       !dlopen(own.dli_fname,RTLD_NOW|RTLD_NODELETE))return {false,"report-callback-code-cannot-be-pinned"};
    auto &reports=MacSpeedEditorReports::state();
    reports.slide.store(image.slide,std::memory_order_relaxed);
    reports.originalRegister.store(reinterpret_cast<std::uintptr_t>(original),std::memory_order_release);
    s.originalClose.store(reinterpret_cast<std::uintptr_t>(originalClose),std::memory_order_release);
    const auto closeResult=s.closeLease.hasLease()?NativePointerLease::Result{NativePointerLease::Status::NoLease}:
        s.closeLease.acquire(image.slide+0x11d293778ULL,reinterpret_cast<std::uintptr_t>(originalClose),
            reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorCloseDevice));
    repairPending=s.closeLease.hasLease() || s.closeLease.needsProtectionRepair();
    if(!closeResult.ok())return {false,"report-close-lease-failed",closeResult.status,closeResult.error};
    const auto result=s.lease.acquire(image.slide+0x11d293790ULL,reinterpret_cast<std::uintptr_t>(original),
        reinterpret_cast<std::uintptr_t>(&OpenGateSpeedEditorRegisterReport));
    repairPending=s.lease.hasLease() || s.lease.needsProtectionRepair() || s.closeLease.hasLease() || s.closeLease.needsProtectionRepair();
    if(!result.ok())return {false,"report-registration-lease-failed",result.status,result.error};
    ++s.owners;owned=true;repairPending=false;
    lock.unlock();requestExistingDevices(true);
    return {true,"native-speed-editor-registration-observation-active",result.status,result.error};
#else
    return {};
#endif
}
}
