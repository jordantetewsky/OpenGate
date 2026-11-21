// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/speededitornativewheelmode.h"
#include <map>
#include <functional>
namespace SpeedEditorWheelModeFixtureSupport {
using Access=Unbound::SpeedEditorNativeWheelMode;
using Address=Access::Address;
struct Fixture {
    static constexpr Address holder=0x30000,manager=0x40000,loop=0x50000;
    Address device,hid;std::function<void(bool,const char *)> check;
    std::map<Address,unsigned char> memory;
    bool verified=true,lockSucceeds=true,writeSucceeds=true,locked=false,closeDuringLock=false;
    Address actualLoop=loop;int locks=0,unlocks=0,setters=0;
    template<class T>void put(Address address,T value) {
        const auto *bytes=reinterpret_cast<const unsigned char *>(&value);
        for(std::size_t i=0;i<sizeof(value);++i)memory[address+i]=bytes[i];
    }
    Fixture(Address device=0x10000,Address hid=0x20000, std::function<void(bool,const char *)> check=[](bool,const char *){})
        :device(device),hid(hid),check(std::move(check)) {
        put(device,Address(0x11d2e94e8ULL));put(device+0x30,Address(0x11d2b9b40ULL));
        put(0x11d2e9538ULL,Address(0x1009afba0ULL));put(0x11d2e9540ULL,Address(0x1009afc50ULL));
        put(0x11d2b9b58ULL,Address(0x1001081b8ULL));put(0x11d2b9b60ULL,Address(0x1001081ecULL));
        put(device+0x318,hid);put(device+0x288,(unsigned char)0);put(device+0x2dc,std::uint32_t(0x1edb));
        put(device+0x2e0,std::uint32_t(0xda0e));put(device+0x90,2);put(device+0xa8,5.0);
        put(device+0x88,std::uint64_t(0));put(device+0xa0,0);
        put(0x11d2b2db0ULL,holder);put(holder,(unsigned char)1);put(holder+8,manager);put(manager+0xa8,loop);
        put(0x11df74450ULL,(unsigned char)0);
    }
    Access access() {
        Access::Port port;
        port.read=[this](Address address,void *output,std::size_t size) {
            auto *bytes=static_cast<unsigned char *>(output);
            for(std::size_t i=0;i<size;++i) {const auto it=memory.find(address+i);if(it==memory.end())return false;bytes[i]=it->second;}
            return true;
        };
        port.verifiedCode=[this]{return verified;};port.currentRunLoop=[this]{return actualLoop;};
        port.lock=[this](Address address) {check(address==device+0x30 && !locked,"native device lock address and ordering");
            ++locks;if(closeDuringLock)put(device+0x288,(unsigned char)1);return locked=lockSucceeds;};
        port.unlock=[this](Address address) {check(address==device+0x30 && locked,"native lock released exactly after protected access");++unlocks;locked=false;};
        port.setMode=[this](Address address,int target) {check(locked && address==device,"mode setter runs inside native device lock");
            ++setters;if(writeSucceeds)put(device+0x90,target);};
        return Access(0,std::move(port));
    }
};
}
