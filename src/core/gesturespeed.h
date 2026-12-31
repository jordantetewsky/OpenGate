// SPDX-License-Identifier: MIT
#pragma once
#include <QObject>
#include <QPointer>
#include <array>
#include <atomic>
#include <functional>

namespace Unbound {
// GUI-thread session state. The two rates survive lift and panel recreation.
// A gesture owns its remainder, never the next gesture or the physical dial.
class GestureSpeed {
public:
    enum class Action { None, Jog, Drag };
    enum class Mode { Fine, Normal, Fast };
    static GestureSpeed &session() {
        static GestureSpeed value;
        return value;
    }
    static QString label(Mode mode) {
        return mode==Mode::Fine?"Fine":mode==Mode::Normal?"Normal":"Fast";
    }
    Mode mode(Action action) const {return modes[action==Action::Drag];}
    double factor(Action action) const {
        if(action==Action::None)return 1.;
        return factor(action,mode(action));
    }
    static double factor(Action action,Mode rate) {
        if(rate==Mode::Fine)return .25;
        if(rate==Mode::Normal)return 1.;
        return action==Action::Jog?2.:1.5;
    }
    void select(Action action,Mode rate) {
        if(action==Action::None || mode(action)==rate)return;
        modes[action==Action::Drag]=rate;
        if(action==Action::Jog)nativeJog.store(rate,std::memory_order_relaxed);
        ++revision[action==Action::Drag];
        if(observer && changed)changed();
    }
    void cycle(Action action) {
        if(action!=Action::None)select(action,Mode((int(mode(action))+1)%3));
    }
    void observe(QObject *owner,std::function<void()> callback) {
        observer=owner;
        changed=std::move(callback);
    }
    class Motion {
    public:
        void reset() {row=Action::None;remainder=0;}
        Action active() const {return row;}
        double use(Action action) {
            const auto &rates=session();
            if(row!=action || revision!=rates.revision[action==Action::Drag]) {
                remainder=0;
                row=action;
                revision=rates.revision[action==Action::Drag];
            }
            return rates.factor(action);
        }
        int scale(Action action,int delta) {
            return apply(use(action),delta);
        }
        // The native queue runs on the device thread. Read only the published
        // rate and keep fractional movement local to that device.
        int scaleNativeJog(int delta) {
            const auto rate=nativeJog.load(std::memory_order_relaxed);
            if(rate!=lastJog)remainder=0;
            lastJog=rate;
            return apply(factor(Action::Jog,rate),delta);
        }
    private:
        int apply(double multiplier,int delta) {
            if(multiplier==1.)return delta;
            if(remainder*delta<0)remainder=0;
            const auto total=delta*multiplier+remainder;
            const int steps=int(total);
            remainder=total-steps;
            return steps;
        }
        Mode lastJog=Mode::Normal;
        Action row=Action::None;
        unsigned revision=0;
        double remainder=0;
    };
private:
    inline static std::atomic<Mode> nativeJog{Mode::Normal};
    std::array<Mode,2> modes{Mode::Normal,Mode::Normal};
    std::array<unsigned,2> revision{};
    QPointer<QObject> observer;
    std::function<void()> changed;
};
}
