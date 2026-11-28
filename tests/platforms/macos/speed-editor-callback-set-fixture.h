// SPDX-License-Identifier: MIT
#pragma once
#include <map>

// IOKit registration is additive, keyed by context. CFSetAddValue does not
// replace an equal entry; null callback removes only that context. Delivery
// snapshots the set, so removing an entry cannot cancel a copied late callback.
// Apple IOKitUser/hid.subproj/IOHIDDevice.c:
// IOHIDDeviceRegisterInputReportCallback and __IOHIDDeviceInputReportCallback.
struct SpeedEditorCallbackSetFixture {
    std::map<void *,IOHIDReportCallback> callbacks;
    void registration(IOHIDReportCallback callback,void *context) {
        if(callback)callbacks.emplace(context,callback);
        else callbacks.erase(context);
    }
    void deliver(IOReturn result,void *sender,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) const {
        const auto pending=callbacks;
        for(const auto &entry:pending)entry.second(entry.first,result,sender,type,id,bytes,length);
    }
};
