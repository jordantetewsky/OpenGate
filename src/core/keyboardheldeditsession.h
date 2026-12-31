// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>

namespace Unbound {
// One explicitly assigned hold key owns a native edit transaction, its jog
// motion and its secondary-key chord assignments. Host-native admission and
// transaction execution remain the platform adapter's responsibility.
class KeyboardHeldEditSession {
public:
    using Key=std::uint32_t;
    enum class Operation { None,Roll,TrimIn,TrimOut,AudioLevel,Move,SlipSource,SlipDestination,TransitionDuration,Slide,Zoom };
    enum class Kind { None,Begin,Move,Chord,End };
    struct Binding {Operation operation=Operation::None;std::map<Key,std::string> chords;};
    struct Effect {Kind kind=Kind::None;Operation operation=Operation::None;int delta=0;std::string command;};
    struct Edge {bool consumed=false;Effect effect;};
    Edge press(Key key,const Binding &binding,bool repeat=false) {
        if(ownedChordKeys.count(key))return {true,{}};
        if(key==held && state!=State::Idle)return {true,{}};
        if(state!=State::Idle) {
            const auto command=current.chords.find(key);
            if(command==current.chords.end())return {};
            ownedChordKeys.insert(key);
            return {true,state==State::Active && !repeat?Effect{Kind::Chord,current.operation,0,command->second}:Effect{}};
        }
        if(repeat || !key || binding.operation==Operation::None)return {};
        held=key;current=binding;state=State::Admitting;
        return {true,{Kind::Begin,current.operation,0,{}}};
    }
    void admit(bool success) {
        if(state==State::Admitting)state=success?State::Active:State::Rejected;
    }
    Effect jog(int signedDelta) const {
        if(state!=State::Active || !signedDelta)return {};
        return {Kind::Move,current.operation,signedDelta,{}};
    }
    Edge release(Key key) {
        if(ownedChordKeys.erase(key))return {true,{}};
        if(state==State::Idle || key!=held)return {};
        const auto result=state==State::Active || state==State::Admitting?Effect{Kind::End,current.operation,0,{}}:Effect{};
        reset();return {true,result};
    }
    Effect cancel() {
        const auto result=state==State::Active || state==State::Admitting?Effect{Kind::End,current.operation,0,{}}:Effect{};
        reset();ownedChordKeys.clear();return result;
    }
    bool active() const{return state==State::Active;}
    bool owns(Key key) const{return (state!=State::Idle && key==held) || ownedChordKeys.count(key)!=0;}
    bool chordAssigned(Key key) const{return state!=State::Idle && current.chords.count(key)!=0;}
private:
    enum class State {Idle,Admitting,Active,Rejected};
    State state=State::Idle;
    Key held=0;
    Binding current;
    std::set<Key> ownedChordKeys;
    void reset(){state=State::Idle;held=0;current={};}
};
}
