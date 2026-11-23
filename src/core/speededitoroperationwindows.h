// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace Unbound {
// Pairs observed native command-reader boundaries without interpreting an edit,
// commit, or cancellation. The adapter owns object lifetime and snapshot reads.
template<class Snapshot> class SpeedEditorOperationWindows {
public:
    enum class Completion { NextRead, ConsumerUnlock, SignalReturn, NativeException, UnprovenUnlock, Superseded, Disarmed };
    struct Window {
        std::uint64_t epoch=0,sequence=0;
        std::uintptr_t event=0;
        int selector=0,value=0;
        Snapshot before{},after{};
        Completion completion=Completion::Superseded;
        bool complete=false;
        std::uint64_t beginTicks=0,endTicks=0;
    };
    static bool relevant(int selector) {
        return selector==298 || selector==366 || selector==362 || selector==304 || selector==306 ||
            selector==307 || selector==311 || selector==605;
    }
    bool pending() const {return active;}
    std::uintptr_t event() const {return current.event;}
    std::uint64_t epoch() const {return current.epoch;}
    // The caller must finish an existing window before admitting the next one.
    bool begin(std::uint64_t epoch,std::uintptr_t event,int selector,int value,const Snapshot &before,std::uint64_t ticks=0) {
        if(active || !epoch || !event || !relevant(selector))return false;
        current={epoch,++sequence,event,selector,value,before,{}};current.beginTicks=ticks;active=true;return true;
    }
    bool finish(const Snapshot &after,Completion why,Window &result,std::uint64_t ticks=0) {
        if(!active)return false;
        current.after=after;current.completion=why;current.endTicks=ticks;
        current.complete=why==Completion::NextRead || why==Completion::ConsumerUnlock;
        result=current;active=false;return true;
    }
    void reset() {active=false;sequence=0;current={};}
private:
    Window current{};
    bool active=false;
    std::uint64_t sequence=0;
};
}
