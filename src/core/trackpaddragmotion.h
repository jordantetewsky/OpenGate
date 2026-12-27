// SPDX-License-Identifier: MIT
#pragma once
#include <QKeyEvent>
#include <QPointF>
#include <QSize>
#include <algorithm>

namespace Unbound {
// The hold key belongs to one drag. A release after finger lift still belongs
// to the original press, even if another gesture has started.
class TrackpadDragMotion {
public:
    enum class Mode { Free, Horizontal, Switchable, Vertical };
    void begin(Mode mode, int key, int horizontalToVertical=0,bool startVertical=false) {
        axisMode=mode;
        conversion=mode==Mode::Vertical || mode==Mode::Switchable?horizontalToVertical:0;
        holdKey=mode==Mode::Switchable ? key : 0;
        if(holdKey && startVertical)claimedKey=holdKey;
        // A previous gesture may still own the key-up event. Only the new
        // gesture's admission state determines which axis starts moving.
        vertical=mode==Mode::Vertical || (holdKey && startVertical);
    }
    void finish() {
        conversion=0;
        holdKey=0;
        vertical=false;
    }
    void deactivate() { claimedKey=0; }
    bool isVertical() const { return vertical; }
    bool usesVerticalInput() const {return vertical && !conversion;}
    bool handleKey(QKeyEvent &event) {
        const int key=event.key();
        if(!key || (key!=holdKey && key!=claimedKey))return false;
        if(event.type()==QEvent::ShortcutOverride) {
            event.accept();
            return true;
        }
        if(event.type()==QEvent::KeyRelease) {
            if(key!=claimedKey)return false;
            if(!event.isAutoRepeat()) {
                claimedKey=0;
                vertical=false;
            }
        } else if(event.type()==QEvent::KeyPress && !event.isAutoRepeat() && key==holdKey) {
            claimedKey=key;
            vertical=true;
        }
        return true;
    }
    QPointF displacement(QPointF motion, bool circular, int steps, double sensitivity, QSize screen) const {
        const double turn=steps/std::max(20.,sensitivity);
        const double x=circular ? turn : motion.x();
        const double y=vertical && conversion?conversion*x:(circular ? (vertical ? turn : 0.) : motion.y());
        return {vertical ? 0. : x*screen.width(),
                vertical || axisMode==Mode::Free ? -y*screen.height() : 0.};
    }
private:
    Mode axisMode=Mode::Free;
    int holdKey=0,claimedKey=0,conversion=0;
    bool vertical=false;
};
}
