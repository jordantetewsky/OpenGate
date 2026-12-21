// SPDX-License-Identifier: MIT
#include "../../../src/core/keyboarddoubletap.h"
#include <cassert>
#include <cstdio>
using Tap=Unbound::KeyboardDoubleTap;
int main() {
    Tap tap;
    assert(!tap.press(1,1,false,false).consumed);
    assert(!tap.release(1,1.01).consumed);
    assert(tap.press(2,2,true,false).consumed);
    assert(tap.release(2,2.02).decision.action==Tap::Action::None);
    assert(tap.press(2,2.1,true,false).decision.action==Tap::Action::Double);
    assert(tap.release(2,2.12).consumed);
    assert(tap.tick(3).action==Tap::Action::None);
    assert(tap.press(2,3,true,false).consumed);
    tap.release(2,3.03);
    assert(tap.tick(3.27).action==Tap::Action::Single);
    assert(tap.tick(3.6).action==Tap::Action::None);
    tap.press(2,4,true,false);
    assert(tap.press(2,4.1,true,true).decision.action==Tap::Action::None);
    assert(tap.tick(4.24).action==Tap::Action::Single);
    assert(tap.release(2,4.3).consumed);
    tap.press(2,5,true,false);tap.release(2,5.01);
    const auto other=tap.press(3,5.05,false,false);
    assert(!other.consumed && other.decision.action==Tap::Action::Single && other.decision.key==2);
    tap.press(2,6,true,false);tap.release(2,6.01);tap.cancel();
    assert(tap.tick(6.5).action==Tap::Action::None);
    tap.press(2,7,true,false,.08);tap.release(2,7.01);
    assert(tap.tick(7.10).action==Tap::Action::Single);
    tap.press(3,8,true,false,.25);tap.release(3,8.01);
    assert(tap.tick(8.13).action==Tap::Action::None);
    assert(tap.press(3,8.20,true,false,.08).decision.action==Tap::Action::Double);
    tap.release(3,8.21);
    std::puts("Keyboard Double Tap timing fixtures passed");
}
