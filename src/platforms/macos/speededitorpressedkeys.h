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
    // Report 4 (0x1009b2b8c) retains the six physical keys per device
    // before the native chord filter. The verified translation initializer
    // maps raw IDs 1–60 to the same logical IDs for the Speed Editor.
    static Result reported(std::uintptr_t history,std::uintptr_t device,int key) {
        if(key<1 || key>60)return Result::Uncertain;
        std::uintptr_t cursor=0;
        if(!read(history,cursor))return Result::Uncertain;
        for(int depth=0;cursor && depth<16;++depth) {
            struct DeviceNode {std::uintptr_t left,right,parent,flags,id;};
            DeviceNode node{};
            if(!read(cursor,node))return Result::Uncertain;
            if(node.id==device)return lookupTree(cursor+0x28,key,true);
            cursor=device<node.id?node.left:node.right;
        }
        return Result::Uncertain;
    }
    static Result lookup(std::uintptr_t device,int key) {
        return lookupTree(device+0x78,key,false);
    }
private:
    static Result lookupTree(std::uintptr_t address,int key,bool physical) {
        struct Header {std::uintptr_t first,root;std::uint64_t count;};
        struct Node {std::uintptr_t left,right,parent;std::uint16_t flags,raw;int logical;};
        Header before{},after{};
        const auto sentinel=address+8;
        if(!read(address,before) || before.count>(physical?6:96) ||
           !before.first || bool(before.root)!=bool(before.count) ||
           (before.first==sentinel)!=(!before.count))return Result::Uncertain;
        auto cursor=before.root;
        auto parent=sentinel;
        bool found=false;
        for(std::uint64_t depth=0;cursor && depth<before.count;++depth) {
            Node node{};
            if(!read(cursor,node) || node.parent!=parent)return Result::Uncertain;
            const auto value=physical?int(node.raw):node.logical;
            if(value==key) {
                if(!physical)return Result::Held;
                found=true;
                break;
            }
            parent=cursor;
            cursor=key<value?node.left:node.right;
        }
        if((cursor && !found) || !read(address,after) || before.first!=after.first ||
           before.root!=after.root || before.count!=after.count)return Result::Uncertain;
        return found?Result::Held:Result::Released;
    }
    template<class T> static bool read(std::uintptr_t address,T &value) {
        return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
    }
};
}
