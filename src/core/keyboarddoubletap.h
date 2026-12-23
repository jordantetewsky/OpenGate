// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace Unbound {
// Recognizes complete down/up/down sequences only for explicitly opted-in keys.
// The input adapter owns native single/dual command delivery and focus checks.
class KeyboardDoubleTap {
public:
    using Key=std::uint32_t;
    enum class Action { None,Single,Double };
    struct Decision {Action action=Action::None;Key key=0;};
    struct Edge {bool consumed=false;Decision decision;};
    explicit KeyboardDoubleTap(double interval=0.12):interval(interval){}
    Edge press(Key key,double time,bool assigned,bool repeat,double keyInterval=0) {
        if(repeat)return {state!=State::Idle && state!=State::Held && key==current,{}};
        Decision previous;
        if(state==State::Waiting) {
            if(key==current && assigned && time<=deadline && time>=released) {
                state=State::SecondDown;return {true,{Action::Double,key}};
            }
            previous={Action::Single,current};clear();
        }
        // A distinct key pressed while the first remains held is an ordinary
        // chord. Resolve the deferred single before passing the new key.
        if(state==State::FirstDown && key!=current) {
            previous={Action::Single,current};state=State::Held;
        }
        if(state!=State::Idle)return {key==current,previous};
        if(!assigned)return {false,previous};
        activeInterval=keyInterval>0?keyInterval:interval;current=key;state=State::FirstDown;deadline=time+activeInterval;
        return {true,previous};
    }
    Edge release(Key key,double time,bool repeat=false) {
        if(state==State::Idle || current!=key)return {};
        if(repeat)return {true,{}};
        if(state==State::FirstDown) {
            if(time>=deadline){const auto result=Decision{Action::Single,current};clear();return {true,result};}
            state=State::Waiting;released=time;deadline=time+activeInterval;return {true,{}};
        }
        if(state==State::SecondDown || state==State::Held){clear();return {true,{}};}
        return {true,{}};
    }
    Decision tick(double time) {
        if((state!=State::Waiting && state!=State::FirstDown) || time<deadline)return {};
        const auto result=Decision{Action::Single,current};
        if(state==State::FirstDown)state=State::Held;else clear();
        return result;
    }
    bool owns(Key key) const{return state!=State::Idle && key==current;}
    bool interceptRepeat(Key key) const{return owns(key) && state!=State::Held;}
    bool awaiting() const {return state==State::Waiting || state==State::FirstDown;}
    Key waitingKey() const{return state==State::Waiting?current:0;}
    // Focus, preset, application and binding changes retire pending commands.
    void cancel(){clear();}
private:
    enum class State {Idle,FirstDown,Waiting,SecondDown,Held};
    State state=State::Idle;
    Key current=0;
    double interval,activeInterval=0,deadline=0,released=0;
    void clear(){state=State::Idle;current=0;deadline=released=0;}
};
}
