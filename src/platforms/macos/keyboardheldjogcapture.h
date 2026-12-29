// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <mutex>

namespace Unbound {
// Hardware queue interception hands ordinary physical JOG deltas to the
// already-admitted keyboard-held native operation. No physical device fields
// are changed and no GUI operation runs on the HID callback thread.
class KeyboardHeldJogCapture {
public:
    enum class Owner { HeldEdit, ColorSelector };
    static bool begin(Owner owner=Owner::HeldEdit){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);if(s.active && s.owner!=owner)return false;s.pending=0;s.active=true;s.owner=owner;return true;}
    static int end(Owner owner=Owner::HeldEdit){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);if(!s.active || owner!=s.owner)return 0;s.active=false;const int delta=s.pending;s.pending=0;return delta;}
    static bool offer(int delta){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);if(!s.active)return false;s.pending=int(std::clamp<long long>(static_cast<long long>(s.pending)+delta,-120,120));return true;}
    static int take(Owner owner=Owner::HeldEdit){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);if(!s.active || owner!=s.owner)return 0;const int delta=s.pending;s.pending=0;return delta;}
private:
    struct State {std::mutex mutex;int pending=0;bool active=false;Owner owner=Owner::HeldEdit;};
    static State &state(){static auto *value=new State;return *value;}
};
}
