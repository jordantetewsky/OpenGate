// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "../../core/trackpadgesturesession.h"
#include <QVector>

namespace Unbound {
// Read the explicitly selected native edit handles from the active timeline.
// All offsets describe the exact image validated by supportedImage(). No native
// getter is invoked, so inspecting an empty selection cannot select an edit.
class TrackpadNativeEditSelection {
public:
    using Kind=TrackpadGestureSession::Route::Kind;
    struct Observation {
        Kind kind=TrackpadGestureSession::Route::None;
        std::uintptr_t timeline=0;
        QVector<std::uintptr_t> points;
        bool operator==(const Observation &other) const {
            return kind==other.kind && timeline==other.timeline && points==other.points;
        }
    };
    static Observation capture() {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return {};
        const auto timeline=activeTimeline(image.slide);
        if(!timeline)return {};
        Observation result;result.timeline=timeline;
        for(std::uintptr_t offset=0x60;offset<=0x90;offset+=0x10) {
            std::uintptr_t scenePair[2]{};
            int strongRef=0;
            if(!read(timeline+offset,scenePair) || !read(scenePair[0]+4,strongRef) || !strongRef || !scenePair[1])return {};
            std::uintptr_t list=0;
            struct Header {int ref,allocated,begin,end;} header{};
            if(!read(scenePair[1]+0xb0,list) || !read(list,header) || header.begin<0 || header.end<header.begin ||
               header.allocated<header.end || header.allocated>4096 || header.end-header.begin>128)return {};
            QVector<std::uintptr_t> points(header.end-header.begin);
            if(!points.isEmpty() && !MacNativeImageVerification::copyMemory(list+0x10+8*header.begin,points.data(),8*points.size()))return {};
            for(auto point:points) {
                std::uintptr_t vtable=0;int type=-1;
                if(!read(point,vtable) || vtable!=image.slide+0x11d479ee8ULL || !read(point+0x28,type) || type<0 || type>2)return {};
                using Route=TrackpadGestureSession::Route;
                const Kind kind=type==0?Route::TrimIn:type==1?Route::TrimOut:Route::Roll;
                if(!result.points.isEmpty() && result.kind!=kind)return {};
                result.kind=kind;result.points.append(point);
            }
        }
        return result;
    }
private:
    template<class T> static bool read(std::uintptr_t address,T &value) {
        return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
    }
    static std::uintptr_t activeTimeline(std::uintptr_t slide) {
        // Initialized singleton -> timeline manager -> active timeline map.
        std::uintptr_t singleton=0,instance=0,manager=0,node=0;
        unsigned char initialized=0;int activeKey=0;
        if(!read(slide+0x11d2b3088ULL,singleton) || !read(singleton,initialized) || !(initialized&1) ||
           !read(singleton+8,instance) || !read(instance+0x48,manager) ||
           !read(manager+0x18,node) || !read(manager+0x48,activeKey))return 0;
        for(int depth=0;node && depth<64;++depth) {
            int key=0;
            if(!read(node+0x20,key))return 0;
            if(key==activeKey) {
                std::uintptr_t entry=0,pair[2]{};int strongRef=0;
                if(!read(node+0x28,entry) || !read(entry+0x18,pair) || !read(pair[0]+4,strongRef) || !strongRef)return 0;
                return pair[1];
            }
            if(!read(node+(key<activeKey?8:0),node))return 0;
        }
        return 0;
    }
};
}
