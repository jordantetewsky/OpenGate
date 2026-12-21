// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "speededitornativerouting.h"
#include <QCoreApplication>
#include <QThread>
#include <array>

namespace Unbound::MacSpeedEditorNativeDispatchContext {
// Resolves the initialized native provider, site and queue on the GUI thread.
// Shared by future physical wheel and trackpad producers; no command is emitted.
struct Result {bool valid=false;std::uintptr_t receiver=0;const char *reason="";std::uintptr_t entry=0;};
inline bool codeMatches(std::uintptr_t slide) {
    const struct {std::uintptr_t address;int size;const char *hash;} guards[]{
            {0x1012f0a34ULL,120,"3fd09758eb6a7963c6bd3e1bb7fbde5cefbe083efa77a4c86c49808f064ae13a"},
            {0x1012f0cd4ULL,40,"c668160275198da3b93c363f131e04e8120a35c8b10739730359a0b143bdd1ab"},
            {0x1011b9600ULL,12,"cfa800658ca9d85d99e93826ae47809e01326820cc0761cbc3ecd625f57bb92a"},
            {0x1012f0c40ULL,20,"92acc4a99c5a8405fdba3694730435263cba59da510f51d9e6f053bebe6e5a9e"},
            {0x10124a27cULL,12,"8e6f5e83e789027d07bcaa38a5eb7a9d9114d4e61a84a98c8f936ba27d783676"},
            {0x1014869f4ULL,416,"af7da53adffd54ee77e102e0ebaa423b18f968850ba6b7931070d4d62cefb662"},
            {0x102d0434cULL,132,"aab3f8ac05e1b89c1ed96af4caeff690d159081221cad27956e6fb520a47e8e5"},
            {0x102d18facULL,3536,"ac0cdd95af0d522f98b3ca3e7258573baeb09e53179f8c854b9205e04192cca9"},
            {0x1009b03dcULL,52,"903658397e199bdf8e57d6098b25ae63425081114a941927f5f8ef2041d2443a"},
            {0x102ad26f8ULL,240,"fbb64c11ed1d9a6a40d3d3128514e857557598b1c0d3c2e6aaa494fe35b9df82"},
            {0x102ad8600ULL,216,"18f02df0e8d21dda1ad8b32edfc101cf5d42b7535e6c3cf36e75a8c61a062714"},
            {0x102ada854ULL,184,"a680398c5a27d705de7d91a045681aacab544dc5ba2688b8a9859a97d6b73b79"},
            {0x102b0bcb0ULL,240,"60bd04784159e2eaeaa50b18b4b5e3a37ddbbcd646775aa754e232f898329393"},
            {0x102b0e800ULL,100,"9afb3d363cb4166a123986235f15ff7e54a6c76fadba56b5c7661be2079aa41a"},
    };
    for(const auto &guard:guards) {
        QByteArray bytes(guard.size,Qt::Uninitialized);
        if(!MacNativeImageVerification::copyMemory(slide+guard.address,bytes.data(),bytes.size()) ||
           QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=guard.hash)return false;
    }
    return true;
}
inline Result resolve(std::uintptr_t slide) {
    if(!QCoreApplication::instance() || QCoreApplication::closingDown() || QThread::currentThread()!=QCoreApplication::instance()->thread())return {false,0,"native-dispatch-context-requires-gui-thread"};
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid || image.slide!=slide)return {false,0,"native-dispatch-image-unverified"};
    static const bool verified=codeMatches(slide);
    if(!verified)return {false,0,"native-dispatch-code-mismatch"};
    using Address=std::uintptr_t;
        const auto copy=MacNativeImageVerification::copyMemory;
        const auto value=[&](Address at,auto &out){return copy(at,&out,sizeof(out));};
        const auto singleton=[&](Address guard,Address storage,Address &out) {
            unsigned char ready=0;Address holder=0;
            return value(slide+guard,ready) && (ready&1) && value(slide+storage,holder) && holder && value(holder,out) && out;
        };
        const auto vector=[&](Address at,Address &begin,Address &end) {
            return value(at,begin) && value(at+8,end) && end>=begin && (end-begin)%8==0 && (end-begin)/8<=64 && (begin || begin==end);
        };
        Address provider=0,site=0,begin=0,end=0;
        if(!singleton(0x11dd2fc30ULL,0x11dd2fc28ULL,provider) ||
           !singleton(0x11dd30d28ULL,0x11dd30d20ULL,site) || !vector(provider+0x18,begin,end))
            return {false,0,"native-dispatch-context-uninitialized"};
        // The existing receiver getters have no callbacks on initialized state.
        // Bound their two vectors before using those exact native getters.
        for(Address entry=begin;entry<end;entry+=8) {
            Address row=0,first=0,last=0;
            if(!value(entry,row) || !row || !vector(row+0x10,first,last))return {false,0,"native-dispatch-context-unreadable"};
            for(Address item=first;item<last;item+=8) {
                Address context=0;std::array<std::uint32_t,3> identity{};
                if(!value(item,context) || !context || !copy(context+8,identity.data(),sizeof(identity)))
                    return {false,0,"native-dispatch-context-unreadable"};
            }
        }
        if(!vector(site+0xa0,begin,end))return {false,0,"native-dispatch-site-unreadable"};
#if defined(__aarch64__)
        const auto receiver=reinterpret_cast<Address (*)()>(slide+0x1009b03dcULL)();
        if(!receiver)return {true,0,""}; // Native context gate intentionally has no receiver.
        Address table=0,entry=0,mutexTable=0,lock=0,unlock=0;
        if(!value(receiver,table) || table!=slide+0x11d3281d0ULL || !value(table+0x50,entry) ||
           (entry!=slide+0x1014869f4ULL && !SpeedEditorNativeRouting::acceptsQueueEntry(slide,entry)) || !value(receiver+0x158,mutexTable) ||
           mutexTable!=slide+0x11d2b9b40ULL || !value(mutexTable+0x18,lock) || lock!=slide+0x1001081b8ULL ||
           !value(mutexTable+0x20,unlock) || unlock!=slide+0x1001081ecULL)
            return {false,0,"native-dispatch-receiver-unverified"};
        return {true,receiver,"",entry};
#else
        return {false,0,"native-dispatch-unsupported-architecture"};
#endif
}
}
