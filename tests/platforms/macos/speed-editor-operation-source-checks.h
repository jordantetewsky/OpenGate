// SPDX-License-Identifier: MIT
#pragma once
#include "speed-editor-native-operation-fixture.h"

// The source effect is substituted; the production Session owns idle admission,
// reentrant cancellation and the real begin/cleanup ordering under test.
inline void checkOperationSourcePreparation() {
    using namespace Unbound::MacSpeedEditorNativeOperation;
    using NativeOperationFixture::Fixture;
    {
        Fixture f;Session session(f.api());int sources=0;
        const auto result=session.begin(Operation::AudioLevel,[&](const auto &eligible) {
            assert(eligible() && !f.begins);++sources;return Result{true,false,{}};
        });
        assert(result.ok && result.active && sources==1 && f.begins==1);
        session.finish();assert(f.ends==1);
    }
    for(int boundary=0;boundary<6;++boundary) {
        Fixture f;auto session=std::make_unique<Session>(f.api());int sources=0;
        const auto result=session->begin(Operation::AudioLevel,[&](const auto &eligible) {
            assert(eligible());++sources;
            if(boundary==0)session->finish();
            if(boundary==1)f.value.currentPage=17;
            if(boundary==2)f.deleteOwner();
            if(boundary==3){f.value.transaction=0x5670;f.value.kind=int(Operation::Roll);}
            if(boundary==4)session.reset();
            if(boundary==5)f.readable=false;
            assert(!eligible());return Result{true,false,{}};
        });
        assert(!result.ok && !result.active && sources==1 && !f.begins && !f.ends);
        if(boundary==3)assert(f.value.transaction==0x5670);
    }
    for(bool exception:{false,true}) {
        Fixture f;Session session(f.api());
        const auto result=session.begin(Operation::AudioLevel,[&](const auto &eligible)->Result {
            assert(eligible());if(exception)throw std::runtime_error("source");
            return {false,false,"source-write-failed"};
        });
        assert(!result.ok && !result.active && !f.begins && !f.ends);
        assert(result.reason==(exception?"native-operation-source-preparation-exception":"source-write-failed"));
    }
    {
        Fixture f;f.value.transaction=0x1230;Session session(f.api());int sources=0;
        const auto result=session.begin(Operation::AudioLevel,[&](const auto &) {++sources;return Result{true,false,{}};});
        assert(!result.ok && !sources && !f.begins && !f.ends);
    }
}
