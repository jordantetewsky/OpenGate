// SPDX-License-Identifier: MIT
#pragma once
#include <cassert>
#include <stdexcept>
#include "../../../src/platforms/macos/speededitornativeoperation.h"

namespace NativeOperationFixture {
using namespace Unbound::MacSpeedEditorNativeOperation;
struct Fixture {
    QObject *owner=new QObject;
    Snapshot value;
    std::shared_ptr<int> compound=std::make_shared<int>(0);
    int begins=0,updates=0,ends=0,lastDelta=0;
    bool targets=true,readable=true,throwBegin=false,throwUpdate=false,throwEnd=false,endCompletes=true;
    std::function<void()> duringBegin,duringUpdate,duringEnd;
    Fixture() {
        value.valid=true;value.owner=reinterpret_cast<std::uintptr_t>(owner);value.currentPage=2;
        value.compound=reinterpret_cast<std::uintptr_t>(compound.get());
    }
    ~Fixture() {delete owner;}
    Api api() {
        return {[] {return QString();},[this] {return readable?value:Snapshot{};},
            [this](QPointer<QObject> guarded,Operation selected) {
                assert(guarded==owner);++begins;
                if(targets) {value.transaction=0x1230;value.kind=int(selected);value.page=value.currentPage;}
                if(duringBegin)duringBegin();
                if(throwBegin)throw std::runtime_error("begin");
            },
            [this](QObject *guarded,const Delta &delta) {
                assert(guarded==owner && delta.fraction==0 && delta.padding==0);
                ++updates;lastDelta=delta.integer;
                if(duringUpdate)duringUpdate();
                if(throwUpdate)throw std::runtime_error("update");
            },
            [this](QObject *guarded) {
                assert(guarded==owner);++ends;
                if(duringEnd)duringEnd();
                if(endCompletes) {value.transaction=0;value.kind=-1;value.page=-1;value.player=0;}
                if(throwEnd)throw std::runtime_error("end");
            },[this](const Snapshot &snapshot) {
                assert(snapshot.compound==reinterpret_cast<std::uintptr_t>(compound.get()));
                return std::static_pointer_cast<void>(compound);
            }};
    }
    void deleteOwner() {delete owner;owner=nullptr;value.valid=false;}
};
}
