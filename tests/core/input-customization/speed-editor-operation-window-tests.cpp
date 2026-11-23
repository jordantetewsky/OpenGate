// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitoroperationwindows.h"
#include <cassert>
#include <iostream>
struct Snapshot {int kind=-1;bool valid=false;};
using Windows=Unbound::SpeedEditorOperationWindows<Snapshot>;
int main() {
    Windows windows;Windows::Window result;
    assert(!windows.begin(0,123,307,10,{15,true}));
    assert(!windows.begin(1,123,557,10,{15,true}));
    assert(windows.begin(1,123,366,1,{-1,true}));
    assert(!windows.begin(1,123,307,10,{15,true}));
    assert(windows.finish({15,true},Windows::Completion::NextRead,result));
    assert(result.complete && result.sequence==1 && result.selector==366 && result.before.kind==-1 && result.after.kind==15);
    assert(windows.begin(1,123,307,10,{15,true}));
    assert(windows.finish({15,true},Windows::Completion::NextRead,result));
    assert(result.complete && result.value==10 && result.sequence==2);
    assert(windows.begin(1,123,306,19,{15,true}));
    assert(windows.finish({-1,true},Windows::Completion::ConsumerUnlock,result));
    assert(result.complete && result.before.kind==15 && result.after.kind==-1);
    // Disappearance is visible, without assigning commit/cancellation semantics.
    assert(windows.begin(1,123,306,3,{4,true}));
    assert(windows.finish({},Windows::Completion::NextRead,result));
    assert(result.complete && !result.after.valid);
    for(auto reason:{Windows::Completion::UnprovenUnlock,Windows::Completion::Superseded,Windows::Completion::Disarmed}) {
        assert(windows.begin(1,123,307,4,{11,true}));
        assert(windows.finish({11,true},reason,result));assert(!result.complete);
    }
    assert(!windows.finish({},Windows::Completion::ConsumerUnlock,result));
    for(const int selector:{304,605}) {
        assert(windows.begin(2,123,selector,0,{6,true}));
        assert(windows.finish({7,true},Windows::Completion::ConsumerUnlock,result));
        assert(result.complete && result.selector==selector);
    }
    windows.reset();assert(windows.begin(3,456,298,1,{}));
    assert(windows.epoch()==3 && windows.event()==456);
    assert(windows.finish({4,true},Windows::Completion::NextRead,result));assert(result.sequence==1);
    std::cout<<"PASS: native operation windows preserve ordering, disappearance, and incomplete boundaries\n";
}
