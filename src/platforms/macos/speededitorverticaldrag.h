// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordialinput.h"
#include "trackpadmousedrag.h"

namespace Unbound {
// Delay admission until a signed half turn. Each additional half turn uses
// the adjacent native row, including when the track heights differ.
class SpeedEditorVerticalDrag {
public:
    explicit SpeedEditorVerticalDrag(TrackpadMouseDrag &drag):drag(drag){}
    void reset(){remainder=0;}
    QString turn(int steps,const std::function<QString(int)> &begin) {
        constexpr int threshold=SpeedEditorDialInput::stepsPerTurn/2;
        remainder+=qBound(-256,steps,256);
        while(qAbs(remainder)>=threshold) {
            const int direction=remainder<0?-1:1;
            remainder-=direction*threshold;
            if(!drag.active()) {
                const auto error=begin(direction);
                if(!error.isEmpty()){reset();return error;}
            } else if(!drag.moveTrack(direction)) {
                // Stay on the last valid track and allow an immediate reversal.
                reset();
                break;
            }
        }
        return {};
    }
private:
    TrackpadMouseDrag &drag;
    int remainder=0;
};
}
