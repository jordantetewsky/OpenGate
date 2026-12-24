// SPDX-License-Identifier: MIT
#pragma once

namespace Unbound {
// Keeps an enabled multi-finger gesture in custody until every contact lifts.
// The caller serializes access between the device and GUI threads.
class TrackpadWheelLifecycle {
public:
    void configure(bool three, bool four) { threeEnabled=three;fourEnabled=four;reset(); }
    void reset() { owned=false;count=0;ownerFingers=0;released=-1; }
    void setPicker(bool active) { picker = active; }
    void observe(int fingers,double now) {
        if(fingers>0 && count==0){released=-1;ownerFingers=0;}
        if(fingers>=count && ((picker && fingers>=2) || (fingers==3 && threeEnabled) || (fingers==4 && fourEnabled))){owned=true;ownerFingers=fingers;}
        if(!fingers && owned){owned=false;released=now;}
        count=fingers;
    }
    int suppressedFingers(double now,bool touchpadTail,bool momentum=false) const {
        // A residual momentum sequence can outlast the initial lift tail.
        // Fresh physical contact invalidates released immediately in observe().
        const double window=momentum?4.0:0.18;
        return (owned || (touchpadTail && released>=0 && now-released<window))?ownerFingers:0;
    }
    bool suppress(double now,bool touchpadTail) const{return suppressedFingers(now,touchpadTail)!=0;}
private:
    bool picker=false;
    bool threeEnabled=false,fourEnabled=false,owned=false;
    int count=0,ownerFingers=0;
    double released=-1;
};
}
