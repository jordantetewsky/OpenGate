// SPDX-License-Identifier: MIT
#include "../../../src/core/trackpadphysics.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using Physics=Unbound::TrackpadPhysics;
int main() {
    Physics::Settings settings;
    settings.three=Physics::Mode::Linear;
    settings.four=Physics::Mode::Off;
    Physics engine(settings);
    assert(engine.sample({1,0.2,0.5,3,1})==0);
    assert(engine.sample({1.01,0.3,0.5,3,1})>0);
    assert(engine.sample({1.02,0.25,0.5,3,1})<0);
    engine.sample({1.03,0,0,0,0});
    assert(engine.moving());
    assert(engine.tick(1.05)<0);
    assert(engine.sample({1.06,0.2,0.5,1,3})==0);
    assert(!engine.moving());
    assert(engine.tick(1.07)==0);
    assert(engine.sample({1.08,0.4,0.5,4,2})==0);
    assert(engine.sample({1.09,0.7,0.5,4,2})==0);
    settings.four=Physics::Mode::Circular;
    engine.configure(settings);
    int turn=0;
    for(int i=0;i<=40;++i) {
        const double a=i*0.1;
        turn+=engine.sample({2.0+i*0.01,0.5+0.1*std::cos(a),0.5+0.1*std::sin(a),4,4});
    }
    assert(turn < -20); // Counterclockwise is backward.
    engine.stop();
    turn=0;
    for(int i=0;i<=40;++i) {
        const double a=-i*0.1;
        turn+=engine.sample({2.5+i*0.01,0.5+0.1*std::cos(a),0.5+0.1*std::sin(a),4,4});
    }
    assert(turn>20); // Clockwise is forward.
    int reverse=0;
    for(int i=1;i<=15;++i) {
        const double a=-4.0+i*0.1;
        reverse+=engine.sample({2.9+i*0.01,0.5+0.1*std::cos(a),0.5+0.1*std::sin(a),4,4});
    }
    assert(reverse<0);
    assert(engine.sample({3.06,0.9,0.5,4,5})==0);
    settings.three=Physics::Mode::Automatic;
    engine.configure(settings);
    int horizontal=0;
    for(int i=0;i<12;++i)horizontal+=engine.sample({3.0+i*0.01,0.2+i*0.01,0.5,3,1});
    assert(horizontal>10);
    engine.stop();
    assert(engine.tick(4)==0);
    for(int fingers:{3,4}) {
        for(bool invert:{false,true}) {
            settings.three=settings.four=Physics::Mode::Circular;settings.invert=invert;
            for(int sign:{-1,1}) {
                engine.configure(settings);
                int total=0;
                for(int i=0;i<50;++i) {
                    const double angle=sign*i*0.1;
                    total+=engine.sample({5+i*0.01,0.5+0.1*std::cos(angle),0.5+0.1*std::sin(angle),fingers,9});
                }
                assert((total>0)==((sign<0)!=invert));
            }
        }
    }
    settings.three=settings.four=Physics::Mode::Automatic;settings.invert=false;
    for(int fingers:{3,4})for(int sign:{-1,1})for(double radius:{0.06,0.25}) {
        engine.configure(settings);
        int finalArc=0;
        for(int i=0;i<100;++i) {
            const auto angle=sign*i*0.04;
            const int delta=engine.sample({7+i*0.01,0.5+radius*std::cos(angle),0.5+radius*std::sin(angle),fingers,9});
            if(i>=25)finalArc+=delta;
        }
        assert((finalArc>0)==(sign<0));
    }
    std::puts("Trackpad physics fixtures passed");
}
