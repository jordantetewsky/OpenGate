// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadphysics.h"

namespace Unbound {
// The picker uses the same centroid and rotary classifier for both finger
// counts. Contact changes re-anchor motion and never arm an accidental swipe.
class ClipColorGesture {
public:
    enum class Action { Browse, Apply, Cancel };
    struct Result { Action action = Action::Browse; int steps = 0; };
    void begin(TrackpadPhysics::Settings settings,bool flick=false) {
        invert = settings.invert;
        settings.three = settings.four = TrackpadPhysics::Mode::Combined;
        settings.threeVertical = settings.fourVertical = true;
        settings.threeLockAxis = settings.fourLockAxis = true;
        if(!flick)settings.flickHalfLife = 0;
        physics.configure(settings);
        reset();
    }
    Result sample(TrackpadPhysics::Sample next) {
        if (!next.fingers) {
            int extra=0;
            if(browsing && direction) {
                physics.sample(next);
                if(physics.moving())extra=direction*std::min(3,int(physics.frameRate()/40));
            }
            reset();
            return {Action::Browse,extra};
        }
        if (next.fingers < 2 || next.fingers > 4) {
            physics.stop();
            fingers = 0;
            changed = true;
            return {};
        }
        if (fingers != next.fingers || identity != next.identity) {
            changed |= fingers != 0;
            fingers = next.fingers;
            identity = next.identity;
            remainder = direction = 0;
            physics.stop();
        }
        // Two contacts have the same motion geometry as the three-finger jog.
        if (next.fingers == 2) {
            next.fingers = 3;
            next.rawContacts = 3;
        }
        const int delta = physics.sample(next);
        if (!delta) return {};
        const int motion = invert ? -delta : delta;
        if (physics.axis() == TrackpadPhysics::Axis::Vertical) {
            if (fingers != 3 || browsing || changed) return {};
            return {motion > 0 ? Action::Cancel : Action::Apply, 0};
        }
        browsing = true;
        const int sign = motion > 0 ? 1 : -1;
        if (direction != sign) {
            direction = sign;
            remainder = 0;
            return {Action::Browse, sign};
        }
        remainder += motion;
        const int steps = remainder / 4;
        remainder %= 4;
        return {Action::Browse, steps};
    }
private:
    void reset() {
        physics.stop();
        fingers = remainder = direction = 0;
        browsing = changed = false;
    }
    TrackpadPhysics physics{TrackpadPhysics::Settings{}};
    std::uint64_t identity = 0;
    int fingers = 0, remainder = 0, direction = 0;
    bool browsing = false, changed = false, invert = false;
};
}
