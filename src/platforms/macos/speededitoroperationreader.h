// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QCoreApplication>
#include <QPointer>
#include <QThread>
#include <cmath>

namespace Unbound::MacSpeedEditorOperationReader {
// Reads only the initialized native keyboard owner and fixed state fields;
// never calls the lazy owner resolver or retains native transaction/clip targets.
struct Snapshot {
    std::uintptr_t owner=0,transaction=0;
    int page=-1,kind=-1,alternate=-1,activeValue=-1,deltaInteger=0;
    double deltaFraction=0;
    bool valid=false,targetNonempty=false;
};
template<class T> inline bool read(std::uintptr_t address,T &value) {
    return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
}
inline bool guiThread() {
    const auto app=QCoreApplication::instance();
    return app && QThread::currentThread()==app->thread();
}
inline std::uintptr_t initializedOwner(std::uintptr_t slide) {
    std::uintptr_t guard=0,holder=0,owner=0,vptr=0;unsigned char ready=0;
    if(!read(slide+0x11d2a2b68ULL,guard) || !read(guard,ready) || !(ready&1) ||
       !read(slide+0x11d2b2e78ULL,holder) || !read(holder,ready) || !(ready&1) ||
       !read(holder+8,owner) || !read(owner,vptr) || vptr!=slide+0x11d472880ULL)return 0;
    return owner;
}
inline Snapshot snapshot(std::uintptr_t slide) {
    Snapshot result;if(!guiThread())return result;
    const auto owner=initializedOwner(slide);if(!owner)return result;
    std::uintptr_t first=0,last=0;
    if(!read(owner+0x18,result.transaction) || !read(owner+0x4c,result.page) ||
       !read(owner+0x50,result.kind) || !read(owner+0x54,result.alternate) ||
       !read(owner+0xa8,result.activeValue) ||
       !read(owner+0x150,first) || !read(owner+0x158,last) ||
       !read(owner+0x1b0,result.deltaInteger) || !read(owner+0x1b8,result.deltaFraction) ||
       !std::isfinite(result.deltaFraction))return {};
    result.owner=owner;result.targetNonempty=first!=last;result.valid=true;return result;
}
using SnapshotReader=Snapshot (*)(std::uintptr_t);
struct Lifetime {
    QPointer<QObject> object;
    std::uintptr_t address=0;
    bool hadOwner=false;
    void capture(const Snapshot &snapshot) {
        clear();
        hadOwner=snapshot.valid;
        if(snapshot.valid) {
            auto *owner=reinterpret_cast<QObject *>(snapshot.owner);
            if(owner->thread()==QThread::currentThread()) {object=owner;address=snapshot.owner;}
        }
    }
    void clear() {object.clear();address=0;hadOwner=false;}
    Snapshot after(std::uintptr_t slide,SnapshotReader readSnapshot=&snapshot) const {
        // No cached address is dereferenced after QObject destruction.
        if(!address)return hadOwner?Snapshot{}:readSnapshot(slide);
        if(object.isNull() || reinterpret_cast<std::uintptr_t>(object.data())!=address)return {};
        const auto result=readSnapshot(slide);return result.owner==address?result:Snapshot{};
    }
};
inline int family(std::uintptr_t slide,const Snapshot &owner,QObject *sender) {
    if(!owner.valid || !sender)return 0;
    std::uintptr_t vptr=0;if(!read(reinterpret_cast<std::uintptr_t>(sender),vptr) || vptr!=slide+0x11d4df648ULL)return 0;
    // CLOSE UP can choose UI kind10 or16; familyKind10 names the family only.
    const struct {std::uintptr_t offset;int kind;} fields[]{{0x280,4},{0x290,15},{0x238,11},{0x220,10}};
    for(const auto &field:fields) {
        std::uintptr_t detector=0;
        if(read(owner.owner+field.offset,detector) && detector==reinterpret_cast<std::uintptr_t>(sender))return field.kind;
    }
    return 0;
}
}
