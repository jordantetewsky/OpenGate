// SPDX-License-Identifier: MIT
#pragma once
#include <QObject>
#include <QPointer>
#include <array>
#include <functional>

namespace Unbound {
// GUI-thread session state. The two rates survive lift and panel recreation.
// A gesture owns its remainder, never the next gesture or the physical dial.
class GestureSpeed {
public:
    enum class Mode { Fine, Normal, Fast };
    static GestureSpeed &session() {
        static GestureSpeed value;
        return value;
    }
    static QString label(Mode mode) {
        return mode==Mode::Fine?"Fine":mode==Mode::Normal?"Normal":"Fast";
    }
    Mode mode(int fingers) const {return modes[fingers==4];}
    double factor(int fingers) const {
        const auto rate=mode(fingers);
        if(rate==Mode::Fine)return .25;
        if(rate==Mode::Normal)return 1.;
        return fingers==3?2.:1.5;
    }
    void select(int fingers,Mode rate) {
        if((fingers!=3 && fingers!=4) || mode(fingers)==rate)return;
        modes[fingers==4]=rate;
        ++revision[fingers==4];
        if(observer && changed)changed();
    }
    void cycle(int fingers) {
        if(fingers==3 || fingers==4)select(fingers,Mode((int(mode(fingers))+1)%3));
    }
    void observe(QObject *owner,std::function<void()> callback) {
        observer=owner;
        changed=std::move(callback);
    }
    class Motion {
    public:
        void reset() {row=0;remainder=0;}
        int active() const {return row;}
        double use(int fingers) {
            const auto &rates=session();
            if(row!=fingers || revision!=rates.revision[fingers==4]) {
                remainder=0;
                row=fingers;
                revision=rates.revision[fingers==4];
            }
            return rates.factor(fingers);
        }
        int scale(int fingers,int delta) {
            const auto multiplier=use(fingers);
            if(multiplier==1.)return delta;
            if(remainder*delta<0)remainder=0;
            const auto total=delta*multiplier+remainder;
            const int steps=int(total);
            remainder=total-steps;
            return steps;
        }
    private:
        int row=0;
        unsigned revision=0;
        double remainder=0;
    };
private:
    std::array<Mode,2> modes{Mode::Normal,Mode::Normal};
    std::array<unsigned,2> revision{};
    QPointer<QObject> observer;
    std::function<void()> changed;
};
}
