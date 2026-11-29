// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/speededitornativesource.h"
#include "speededitornativedeviceaccess.h"
#include <algorithm>
#include <array>
#include <optional>
#include <cstring>

namespace Unbound {
// Read-only, callback-scoped projection of native DOWN admission and logical
// remapping. The report filter owns the resulting episode snapshot. This reader
// never inserts pressed keys, dispatches actions or owns physical input.
class SpeedEditorNativePhysicalPolicy {
public:
    using Address=SpeedEditorNativeDeviceAccess::Address;
    using Result=SpeedEditorNativeSource;
    struct Port:SpeedEditorNativeDeviceAccess::Port {
        std::function<std::optional<bool>()> contextSuppressed;
        std::function<std::uint16_t(std::uint16_t)> remap;
        std::function<std::optional<int>()> replayTransportState;
    };
    SpeedEditorNativePhysicalPolicy(Address slide,Port port):slide(slide),port(std::move(port)) {}
    std::optional<bool> sourceEnabled(Address device,Address hid)const {
        if(*access().preflight(device,hid))return {};
        const auto manager=access().manager();Address selected=0;
        if(!manager || !read(manager+0xa0,selected))return {};
        if(!selected || selected==device)return true;
        // The original parser reads these shared device-base fields on this
        // same manager HID loop. Copy only; do not select or retain that device.
        std::uint64_t count=0;int held=0;
        if(!read(selected+0x88,count) || !read(selected+0xa0,held))return {};
        return count==0 && held==0;
    }
    Result observe(Address device,Address hid,std::uint16_t raw,SpeedEditorNativeSource::Observation observation)const {
        if(observation==SpeedEditorNativeSource::Observation::AfterForward)return pressed(device,hid,raw);
        return readDown(device,hid,raw,observation==SpeedEditorNativeSource::Observation::Initial);
    }
    Result readDown(Address device,Address hid,std::uint16_t raw,bool initialObservation=false)const {
        if(!raw || !port.remap || !port.contextSuppressed || *access().preflight(device,hid))return {};
        if(initialObservation)return pressed(device,hid,raw,true);
        const auto source=sourceEnabled(device,hid);if(!source)return {};
        if(!*source)return {raw,true,false};
        // Match native ordering: context gate precedes debug remapping, and its
        // TLS read lease ends before the nonrecursive device lock is acquired.
        const auto suppressed=port.contextSuppressed();if(!suppressed)return {};
        unsigned char disabled=0;
        if(!read(slide+0x11df75768ULL,disabled))return {};
        if(*suppressed || (disabled&1))return {raw,true,false};
        const auto logical=port.remap(raw);if(!logical || logical>99)return {};
        unsigned char replay=0,forced=0;
        if(!read(slide+0x11df7b0d9ULL,replay) || !read(slide+0x11df75769ULL,forced))return {};
        if((replay&1) || forced==1) {
            if(globalReject(logical,forced))return {logical,true,false};
            if((logical>=28 && logical<=30) || logical==97) {
                if(!port.replayTransportState)return {};
                const auto state=port.replayTransportState();if(!state)return {};
                if(*state==1)return {logical,true,false};
            }
        }
        SpeedEditorNativeDeviceAccess::Lock lock(port,device+0x30);if(!lock.held || *access().identity(device,hid))return {};
        Keys keys;if(!readKeys(device,keys))return {};
        // A second raw identity mapping to an already held logical identity
        // invokes native release/repress cleanup. That is not a simple DOWN.
        if(keys.contains(logical))return {};
        keys.values[keys.size++]=logical;
        std::sort(keys.values.begin(),keys.values.begin()+keys.size);
        return {logical,true,chordAccepted(keys)};
    }
    // After an unchanged native callback, actual tree membership is authority.
    // For initial adoption, absence cannot establish how an earlier DOWN ran.
    Result pressed(Address device,Address hid,std::uint16_t raw,bool initialObservation=false)const {
        if(!raw || !port.remap || *access().preflight(device,hid))return {};
        const auto logical=port.remap(raw);if(!logical || logical>99)return {};
        SpeedEditorNativeDeviceAccess::Lock lock(port,device+0x30);if(!lock.held || *access().identity(device,hid))return {};
        Keys keys;if(!readKeys(device,keys))return {};
        const bool entered=keys.contains(logical);
        return initialObservation && !entered?Result{}:Result{logical,true,entered};
    }
    static const SpeedEditorNativePhysicalPolicy &native() {
        static const auto result=[] {
            const auto &image=MacNativeImageVerification::supportedImage();Port port;
#if defined(__aarch64__)
            if(image.valid) {
                const auto base=image.slide;SpeedEditorNativeDeviceAccess::nativePort(port,base);
                port.verifiedCode=[base] {static const bool valid=codeMatches(base);return valid;};
                port.remap=[base](std::uint16_t raw) {return std::uint16_t(reinterpret_cast<unsigned (*)(unsigned)>(base+0x1009b3f24ULL)(raw));};
                port.contextSuppressed=[base]()->std::optional<bool> {
                    reinterpret_cast<void (*)()>(base+0x1012f0a34ULL)();
                    struct Lease {Address base;~Lease(){reinterpret_cast<void (*)()>(base+0x1012f0c40ULL)();}} lease{base};
                    const auto context=reinterpret_cast<Address (*)()>(base+0x1012f0cd4ULL)();std::uint32_t value=0;
                    if(!context || !MacNativeImageVerification::copyMemory(context+0x46c0,&value,sizeof(value)))return {};
                    return value!=0;
                };
                port.replayTransportState=[base]()->std::optional<int> {
                    Address provider=0,vptr=0,entry=0;
                    // Both the static fallback and the Fairlight initialization
                    // path construct this same Resolve-owned wrapper. The latter
                    // passes the wrapper into the DLL; the queried object is not
                    // a DLL-supplied implementation. Never initialize it here.
                    if(!MacNativeImageVerification::copyMemory(base+0x11df75ac0ULL,&provider,sizeof(provider)) || !provider ||
                       !MacNativeImageVerification::copyMemory(provider,&vptr,sizeof(vptr)) || vptr!=base+0x11d2f23c0ULL ||
                       !MacNativeImageVerification::copyMemory(vptr+0x118,&entry,sizeof(entry)) || entry!=base+0x100c01e80ULL)return {};
                    alignas(8) std::array<unsigned char,40> state{};
                    // This verified body ignores its receiver and reads native
                    // session/transport state. Do not retain/dereference the
                    // borrowed wrapper after its identity check.
                    if(!reinterpret_cast<bool (*)(Address,void *)>(base+0x100c01d24ULL)(0,state.data()))return {};
                    int value=0;std::memcpy(&value,state.data()+0x18,sizeof(value));return value;
                };
            }
#endif
            return SpeedEditorNativePhysicalPolicy(image.slide,std::move(port));
        }();return result;
    }
private:
    Address slide;Port port;
    SpeedEditorNativeDeviceAccess access()const{return {slide,port};}
    template<class T>bool read(Address address,T &value)const{return port.read && port.read(address,&value,sizeof(value));}
    struct Keys {
        std::array<std::uint16_t,44> values{};std::size_t size=0;
        bool contains(std::uint16_t key)const{return std::find(values.begin(),values.begin()+size,key)!=values.begin()+size;}
    };
    bool readKeys(Address device,Keys &keys)const {
        Address root=0;std::uint64_t count=0;
        if(!read(device+0x80,root) || !read(device+0x88,count) || count>43 || bool(root)!=bool(count))return false;
        struct Node {Address pointer;int lower,upper;};
        std::array<Node,43> pending{};std::array<Address,43> visited{};std::size_t size=0;
        if(root)pending[size++]={root,0,100};
        while(size) {
            const auto node=pending[--size];
            if(keys.size>=count || std::find(visited.begin(),visited.begin()+keys.size,node.pointer)!=visited.begin()+keys.size)return false;
            Address left=0,right=0;int key=0;
            if(!read(node.pointer,left) || !read(node.pointer+8,right) || !read(node.pointer+0x1c,key) || key<=node.lower || key>=node.upper)return false;
            visited[keys.size]=node.pointer;keys.values[keys.size++]=std::uint16_t(key);
            if(left){if(size==pending.size())return false;pending[size++]={left,node.lower,key};}
            if(right){if(size==pending.size())return false;pending[size++]={right,key,node.upper};}
        }
        return keys.size==count;
    }
    static bool globalReject(unsigned logical,unsigned forced) {
        if(logical<=62) {
            if((UINT64_C(0x6000c00080007e00)>>logical)&1)return true;
            return logical>=1 && logical<=6 && (forced&1);
        }
        const auto index=logical-63;if(index>36)return false;
        return ((UINT64_C(0x11801f8000)>>index)&1) || (index<=3 && (forced&1));
    }
    static bool pairAllowed(unsigned a,unsigned b) {
        if(a>b)std::swap(a,b);
        if(a==7 && b==8)return true;
        if((a==7 || a==8) && b>=9 && b<=11)return true;
        if(b>=85 && b<=90 && ((a>=51 && a<=58) || a==1 || a==2 || a==76 || a==71 || a==4))return true;
        return a>=51 && a<=58 && (b==84 || b==76);
    }
    static bool tripleAllowed(const Keys &keys) {
        return keys.size==3 && keys.values[0]>=51 && keys.values[0]<=58 && keys.values[1]==84 && keys.values[2]>=85 && keys.values[2]<=90;
    }
    static bool chordAccepted(const Keys &keys) {
        if(keys.size==1)return true;
        if(keys.size==3)return tripleAllowed(keys);
        if(keys.size!=2)return false;
        const auto a=keys.values[0],b=keys.values[1];
        if(pairAllowed(a,b))return true;
        // Native also permits a two-key subset of any allowed triple.
        return a==84 && b>=85 && b<=90;
    }
    static bool codeMatches(Address base) {
        const struct {Address address;int size;const char *hash;} ranges[]{
            {0x1009b2bbcULL,64,"afa7377925457d961a5f15e5b371ad35acf80c45616cb5f8aeb945cc6a78406c"},
            {0x100bf4b08ULL,52,"83d3b395055de95a68df536707d909233337b9d3f4b8125f368f9c3be432dd25"},
            {0x1009b30e0ULL,2668,"1760575306b949d40c9843b9847bded15f5077388a2ece17dcb5a1f5c41b2931"},
            {0x1009b3f24ULL,840,"89d9abb90f00331ea1c77c1c47eadce939f1f962b10be28223a0e08ecf196091"},
            {0x1009b82fcULL,1620,"a50f715bafdced8cb815b9144909d867b1207a306cdbbac1e3947707afb30fda"},
            {0x1009b8978ULL,704,"f6bc37eceb7481c40e949883ed71bccbb71acff1bc0acffbafe2f5dbcbf241fc"},
            {0x1012f0a34ULL,120,"3fd09758eb6a7963c6bd3e1bb7fbde5cefbe083efa77a4c86c49808f064ae13a"},
            {0x1012f0cd4ULL,40,"c668160275198da3b93c363f131e04e8120a35c8b10739730359a0b143bdd1ab"},
            {0x1012f0c40ULL,20,"92acc4a99c5a8405fdba3694730435263cba59da510f51d9e6f053bebe6e5a9e"},
            {0x1012f0c54ULL,128,"99fb147959fdd195d0bcf724c30d00186497f783c75b8ebbcdcef08611db4768"},
            {0x1011b9600ULL,12,"cfa800658ca9d85d99e93826ae47809e01326820cc0761cbc3ecd625f57bb92a"},
            {0x1011ff11cULL,12,"ecb4880e2128a0b6fa56ceb1552684941a97926fb298b6bbac71fd79e74f5f12"},
            {0x1001081b8ULL,52,"c4f3570f71bd2b320cb88b234c4f3a6e6bded668f876d87d4ffc05b76b99e95e"},
            {0x1001081ecULL,28,"919e999abb40dd03cd9526cfae9288659ffc5b8cf554107d0d66762f1f405587"},
            {0x100c01e80ULL,4,"a6b9b5518595e859824920f69e67b1daf58ddeeecbfa130c9f2e3ba6e46fb1c3"},
            {0x100c01d24ULL,348,"da5dcde18a37bd1bd317276e77c1142cd13cf443683fd2d0e5a5832900040a49"},
            {0x100bfd864ULL,152,"6eb0427433573f094295093e5e020eb902b0bf7029dcc04bac57e04f74facd82"},
            {0x108554030ULL,8,"1cfabff28e4788390030eddd710ec196f96ce7f238232080522f0d1e6a70024e"},
            {0x1085c3488ULL,112,"d9f0af37592e6f0c4bc14d75fa32cdd3a100de480440c6ed2ea9ec8536d49a10"},
            {0x1085c325aULL,56,"351a9ea4375713cfdef3b1fa5b91140e089d42079128a048db6739674e2bf6fd"},
            {0x1085c342cULL,92,"dc95bc6a046927dcaf0abe5fbc9d029131fccbe86773bee59191332b12597e93"},
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(base+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
        }
        return true;
    }
};
}
