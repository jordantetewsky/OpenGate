// SPDX-License-Identifier: MIT
#include "../../../src/core/keyboardheldeditsession.h"
#include "../../../src/platforms/macos/keyboardheldjogcapture.h"
#include <cassert>
#include <cstdio>
using Session=Unbound::KeyboardHeldEditSession;
int main() {
    Session session;
    for(const auto operation:{Session::Operation::Roll,Session::Operation::TrimIn,Session::Operation::TrimOut}) {
        Session::Binding binding{operation,{{3,"extend-edit-to-playhead"}}};
        assert(session.press(2,binding).effect.kind==Session::Kind::Begin);
        assert(session.jog(4).kind==Session::Kind::None);
        session.admit(true);
        assert(session.jog(4).delta==4 && session.jog(-4).operation==operation);
        auto chord=session.press(3,{});
        assert(chord.consumed && chord.effect.kind==Session::Kind::Chord && chord.effect.command=="extend-edit-to-playhead");
        assert(session.press(3,{},true).effect.kind==Session::Kind::None);
        assert(!session.press(4,{}).consumed);
        assert(session.release(2).effect.kind==Session::Kind::End);
        assert(session.jog(5).kind==Session::Kind::None);
        assert(session.release(3).consumed);
    }
    session.press(2,{Session::Operation::Roll,{}});session.admit(false);
    assert(session.jog(1).kind==Session::Kind::None);
    assert(session.release(2).effect.kind==Session::Kind::None);
    session.press(2,{Session::Operation::TrimIn,{}});session.admit(true);
    assert(session.cancel().kind==Session::Kind::End);
    assert(!session.active());
    using Capture=Unbound::KeyboardHeldJogCapture;
    assert(!Capture::offer(7));Capture::begin();
    assert(Capture::offer(5) && Capture::offer(-2) && Capture::take()==3);
    assert(Capture::offer(1000) && Capture::end()==120);
    assert(!Capture::offer(5));Capture::begin();assert(Capture::take()==0);Capture::end();
    std::puts("Keyboard held-edit motion, physical jog capture and chord fixtures passed");
}
