// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/trackpadphysics.h"
#include "../../core/trackpadwheellifecycle.h"
#include "../../core/trackpadmonitorfeed.h"
#include <CoreFoundation/CoreFoundation.h>
#include <QMetaObject>
#include <QObject>
#include <QString>
#include <chrono>
#include <dlfcn.h>
#include <functional>
#include <mutex>
#include <array>

namespace Unbound {
// Owns the Mac contact-frame registration and bounded GUI handoff. No gesture
// decisions or Resolve commands run on Apple's input callback thread.
class TrackpadHardware : public QObject {
public:
    using Sample=TrackpadPhysics::Sample;
    explicit TrackpadHardware(QObject *parent):QObject(parent){}
    ~TrackpadHardware() override {stop();}
    std::function<void(const Sample *,std::size_t)> frames;
    static double now() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void configureWheel(bool three,bool four) {
        std::lock_guard<std::mutex> lock(mutex());wheel.configure(three,four);
    }
    void capturePicker(bool enabled) {
        std::lock_guard<std::mutex> lock(mutex());
        picker = enabled;
        wheel.setPicker(enabled);
        if (enabled && lastObservedCount >= 2) wheel.observe(lastObservedCount, now());
    }
    int suppressWheel(bool touchpadTail,bool momentum=false) {
        std::lock_guard<std::mutex> lock(mutex());return wheel.suppressedFingers(now(),touchpadTail,momentum);
    }
    Sample monitorSample() {std::lock_guard<std::mutex> lock(mutex());return latestMonitorSample;}
    QString start() {
        if(devices)return {};
        // Keep this framework loaded for the process: the OS owns callback threads.
        static void *library=dlopen("/System/Library/PrivateFrameworks/MultitouchSupport.framework/MultitouchSupport",RTLD_NOW|RTLD_LOCAL);
        if(!library)return "Trackpad framework unavailable.";
        Dl_info info{};
        if(!dladdr(reinterpret_cast<void *>(&callback),&info) || !info.dli_fname ||
           !dlopen(info.dli_fname,RTLD_NOW|RTLD_NODELETE))return "Trackpad callback code cannot be retained.";
        const auto create=reinterpret_cast<CFArrayRef (*)()>(dlsym(library,"MTDeviceCreateList"));
        registerCallback=reinterpret_cast<Registration>(dlsym(library,"MTRegisterContactFrameCallback"));
        unregisterCallback=reinterpret_cast<Registration>(dlsym(library,"MTUnregisterContactFrameCallback"));
        startDevice=reinterpret_cast<void (*)(void *,int)>(dlsym(library,"MTDeviceStart"));
        stopDevice=reinterpret_cast<void (*)(void *)>(dlsym(library,"MTDeviceStop"));
        if(!create || !registerCallback || !unregisterCallback || !startDevice || !stopDevice)
            return "Trackpad registration or teardown unavailable.";
        devices=create();
        if(!devices || CFArrayGetCount(devices)==0){if(devices)CFRelease(devices);devices=nullptr;return "No trackpad found.";}
        {std::lock_guard<std::mutex> lock(mutex());active()=this;}
        for(CFIndex i=0;i<CFArrayGetCount(devices);++i) {
            auto *device=const_cast<void *>(CFArrayGetValueAtIndex(devices,i));
            registerCallback(device,callback);startDevice(device,0);
        }
        return {};
    }
    void stop() {
        {std::lock_guard<std::mutex> lock(mutex());if(active()==this)active()=nullptr;pendingCount=0;posted=false;contactDevice=nullptr;lastObservedCount=0;multiContactSession=false;wheel.reset();++generation;}
        if(!devices)return;
        for(CFIndex i=0;i<CFArrayGetCount(devices);++i) {
            auto *device=const_cast<void *>(CFArrayGetValueAtIndex(devices,i));
            unregisterCallback(device,callback);stopDevice(device);
        }
        CFRelease(devices);devices=nullptr;
    }
private:
    struct Point {float x,y;};
    struct Vector {Point position,velocity;};
    struct Finger {
        int frame;double timestamp;int identifier,state,fingerId,handId;
        Vector normalized;float size;int zero1;float angle,majorAxis,minorAxis;
        Vector absolute;int zero2,zero3;float density;
    };
    static_assert(sizeof(Finger)==96,"MultitouchSupport contact layout");
    using Callback=int (*)(void *,void *,int,double,int);
    using Registration=void (*)(void *,Callback);
    CFArrayRef devices=nullptr;
    Registration registerCallback=nullptr,unregisterCallback=nullptr;
    void (*startDevice)(void *,int)=nullptr;
    void (*stopDevice)(void *)=nullptr;
    void *contactDevice=nullptr;
    std::array<Sample,32> pending{};
    Sample latestMonitorSample;
    std::size_t pendingCount=0;
    int lastObservedCount=0;
    bool multiContactSession=false, picker=false;
    bool posted=false;
    TrackpadWheelLifecycle wheel;
    std::uint64_t generation=0;
    static std::mutex &mutex(){static auto *value=new std::mutex;return *value;}
    static TrackpadHardware *&active(){static TrackpadHardware *value=nullptr;return value;}
    static int callback(void *device,void *contacts,int count,double,int) {
        std::lock_guard<std::mutex> lock(mutex());
        auto *owner=active();if(!owner || count<0 || count>32)return 0;
        Sample sample;sample.time=now();sample.rawContacts=count;
        const auto *fingers=static_cast<const Finger *>(contacts);
        const bool monitor=TrackpadMonitorFeed::observed();
        for(int i=0;fingers && i<count;++i) {
            const auto &finger=fingers[i];
            if(finger.state!=3 && finger.state!=4)continue;
            if(monitor && sample.monitorCount<4) {
                sample.monitorPoints[sample.monitorCount*2]=finger.normalized.position.x;
                sample.monitorPoints[sample.monitorCount*2+1]=finger.normalized.position.y;++sample.monitorCount;
            }
            ++sample.fingers;sample.x+=finger.normalized.position.x;sample.y+=finger.normalized.position.y;
            sample.identity+=std::uint64_t(std::uint32_t(finger.identifier))*0x9e3779b97f4a7c15ULL;
        }
        if(owner->contactDevice && owner->contactDevice!=device)return 0;
        if(sample.fingers) {
            owner->contactDevice=device;sample.x/=sample.fingers;sample.y/=sample.fingers;
        } else if(!owner->contactDevice)return 0;
        else owner->contactDevice=nullptr;
        owner->wheel.observe(sample.fingers,sample.time);
        if(monitor)owner->latestMonitorSample=sample;
        // Ordinary one/two-finger movement needs only contact-count edges.
        // After a multi-contact gesture, keep reporting the remaining contacts
        // until a complete lift so a staggered release cannot become scrolling.
        const bool countChanged=sample.fingers!=owner->lastObservedCount;
        owner->lastObservedCount=sample.fingers;
        if(sample.fingers>=3 || (owner->picker && sample.fingers>=2))owner->multiContactSession=true;
        if(!sample.fingers)owner->multiContactSession=false;
        if(!countChanged && !owner->multiContactSession)return 0;
        if(owner->pendingCount==owner->pending.size()) {
            owner->pendingCount=0;sample.identity^=0x8000000000000000ULL;
        }
        owner->pending[owner->pendingCount++]=sample;
        if(!owner->posted) {
            owner->posted=true;const auto epoch=owner->generation;
            QMetaObject::invokeMethod(owner,[owner,epoch]{owner->drain(epoch);},Qt::QueuedConnection);
        }
        return 0;
    }
    void drain(std::uint64_t epoch) {
        std::array<Sample,32> batch{};std::size_t count=0;
        {std::lock_guard<std::mutex> lock(mutex());if(epoch!=generation)return;posted=false;
            count=pendingCount;std::copy_n(pending.begin(),count,batch.begin());pendingCount=0;}
        if(frames)frames(batch.data(),count);
    }
};
}
