// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"

namespace Unbound {
// Resolve 21.1.1 ARM64 keeps logical buttons in a tree even for keys whose
// release never enters the command queue. Read only a bounded search path,
// using checked copies and a stable header. A torn snapshot is not a key-up.
class SpeedEditorPressedKeys {
public:
    enum class Result { Held, Released, Uncertain };
    static Result lookup(std::uintptr_t device,int key) {
        struct Header {std::uintptr_t first,root;std::uint64_t count;};
        struct Node {std::uintptr_t left,right,parent;std::uint32_t flags;int key;};
        Header before{},after{};
        if(!read(device+0x78,before) || before.count>96 ||
           !before.first || bool(before.root)!=bool(before.count) ||
           (before.first==device+0x80)!=(!before.count))return Result::Uncertain;
        auto cursor=before.root;
        auto parent=device+0x80;
        for(std::uint64_t depth=0;cursor && depth<before.count;++depth) {
            Node node{};
            if(!read(cursor,node) || node.parent!=parent)return Result::Uncertain;
            if(node.key==key)return Result::Held;
            parent=cursor;
            cursor=key<node.key?node.left:node.right;
        }
        if(cursor || !read(device+0x78,after) || before.first!=after.first ||
           before.root!=after.root || before.count!=after.count)return Result::Uncertain;
        return Result::Released;
    }
private:
    template<class T> static bool read(std::uintptr_t address,T &value) {
        return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
    }
};
}
