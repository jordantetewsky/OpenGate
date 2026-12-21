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
    static void begin(){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);s.pending=0;s.active=true;}
    static int end(){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);s.active=false;const int delta=s.pending;s.pending=0;return delta;}
    static bool offer(int delta){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);if(!s.active)return false;s.pending=int(std::clamp<long long>(static_cast<long long>(s.pending)+delta,-120,120));return true;}
    static int take(){auto &s=state();std::lock_guard<std::mutex> lock(s.mutex);const int delta=s.pending;s.pending=0;return delta;}
private:
    struct State {std::mutex mutex;int pending=0;bool active=false;};
    static State &state(){static auto *value=new State;return *value;}
};
}
