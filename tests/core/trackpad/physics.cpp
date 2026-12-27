// SPDX-License-Identifier: MIT
#include "../../../src/core/trackpadphysics.h"
#include "../../../src/core/clipcolorgesture.h"
#include "../../../src/core/timelineclipfollow.h"
#include "../../../src/core/trackpadwheellifecycle.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using Physics=Unbound::TrackpadPhysics;
int main() {
    for(const int sign:{-1,1}) {
        Physics::Settings settings;
        settings.four=Physics::Mode::Linear;
        settings.fourLockAxis=true;
        Physics drag(settings);
        Physics::Sample sample{1,.5,.5,4,7};
        drag.sample(sample);
        sample.time+=.02;
        sample.x+=.02;
        assert(drag.sample(sample)>0 && drag.axis()==Physics::Axis::Horizontal);
        drag.stop();
        drag.sample(sample,true);
        int turns=0;
        for(int i=1;i<=90;++i) {
            const double phase=sign*i*.06;
            sample.time+=.01;
            sample.x=.52+.09*std::sin(phase);
            sample.y=.5+.09*(std::cos(phase)-1.);
            const int delta=drag.sample(sample,true);
            if(drag.axis()==Physics::Axis::Circular)turns+=delta;
        }
        assert(turns*sign>0);
        drag.stop();
        drag.sample(sample);
        sample.time+=.02;
        sample.x-=.02;
        assert(drag.sample(sample)<0 && drag.axis()==Physics::Axis::Horizontal);
    }
    using Picker = Unbound::ClipColorGesture;
    for(int contacts:{2,3,4}) {
        const auto flick=[contacts](bool enabled) {
            Picker picker;
            picker.begin({},enabled);
            for(int i=0;i<9;++i)picker.sample({1.+i*.01,.3+i*.02,.5,contacts,1});
            return picker.sample({1.09,0,0,0}).steps;
        };
        assert(flick(false)==0 && flick(true)>0);
    }
    auto circle = [](int contacts) {
        Picker picker;
        picker.begin({});
        int steps = 0;
        for (int i=0;i<=160;++i) {
            const double phase = i*6.283185307179586/160.;
            const auto result = picker.sample({1.+i*.01,.5+.15*std::cos(phase),.5+.15*std::sin(phase),contacts,1});
            assert(result.action == Picker::Action::Browse);
            steps += result.steps;
        }
        assert(picker.sample({3.,0,0,0}).steps == 0);
        return steps;
    };
    const int two = circle(2);
    assert(two != 0 && two == circle(3));
    for (const int contacts : {2,3}) {
        for (const int direction : {-1,1}) {
            Picker picker;
            picker.begin({});
            auto action = Picker::Action::Browse;
            for (int i=0;i<40 && action==Picker::Action::Browse;++i)
                action = picker.sample({1.+i*.01,.5,.5+direction*i*.006,contacts,1}).action;
            assert(action == (contacts==2 ? Picker::Action::Browse :
                              direction>0 ? Picker::Action::Cancel : Picker::Action::Apply));
        }
    }
    using Unbound::timelineClipFollowOffset;
    assert(timelineClipFollowOffset(100,200,500,1)==0);
    assert(timelineClipFollowOffset(440,490,500,1)>0);
    assert(timelineClipFollowOffset(5,55,500,-1)<0);
    assert(timelineClipFollowOffset(-150,-100,500,1)<0);
    assert(timelineClipFollowOffset(510,560,500,-1)>0);
    assert(timelineClipFollowOffset(-500,1000,500,1)>0);
    assert(timelineClipFollowOffset(-500,1000,500,-1)<0);
    using Unbound::ClipMoveFollow;
    assert(timelineClipFollowOffset(440,490,500,1,ClipMoveFollow::PageJump)>400);
    assert(timelineClipFollowOffset(5,55,500,-1,ClipMoveFollow::PageJump)<-400);
    assert(timelineClipFollowOffset(440,490,500,1,ClipMoveFollow::Off)==0);
    assert(timelineClipFollowOffset(-100,-50,500,1,ClipMoveFollow::PageJump)==0);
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
    settings.threeLockAxis=settings.fourLockAxis=true;
    settings.threeVertical=settings.fourVertical=true;
    for(int fingers:{3,4})for(int sign:{-1,1})for(bool vertical:{false,true}) {
        engine.configure(settings);int total=0;
        for(int i=0;i<20;++i) {
            auto delta=engine.sample({9+i*0.01,0.5+(vertical?0.0003*std::sin(i):sign*i*0.006),0.5+(vertical?sign*i*0.006:0.0003*std::sin(i)),fingers,1});
            if(delta)assert(engine.axis()==(vertical?Physics::Axis::Vertical:Physics::Axis::Horizontal));
            total+=delta;
        }
        assert(total*sign>0);
    }
    for(int fingers:{3,4})for(int sign:{-1,1}) {
        engine.configure(settings);int total=0;
        for(int i=0;i<24;++i) {
            const auto offset=0.002*std::sin(i*0.45);
            const auto delta=engine.sample({9+i*0.01,0.5+sign*i*0.009,0.5+offset,fingers,4});
            if(delta)assert(engine.axis()==Physics::Axis::Horizontal);
            total+=delta;
        }
        assert(total*sign>0);
    }
    for(int fingers:{3,4})for(int sign:{-1,1})for(double radius:{0.06,0.25}) {
        engine.configure(settings);int total=0;
        for(int i=0;i<100;++i) {
            const auto angle=sign*i*0.04;
            auto delta=engine.sample({9+i*0.01,0.5+radius*std::cos(angle),0.5+radius*std::sin(angle),fingers,1});
            if(delta)assert(engine.axis()==Physics::Axis::Circular);
            total+=delta;
        }
        assert(total*sign<0);
    }
    // Vertical swipes on a mapped modifier layer can begin with a small
    // sideways curve as the fingers land. The axis must remain vertical.
    for(int fingers:{3,4})for(int sign:{-1,1}){
        engine.configure(settings);int total=0;
        for(int i=0;i<24;++i){
            const double lateral=.0025*std::sin(i*.8);
            const int delta=engine.sample({9+i*.01,.5+lateral,.5+sign*i*.008,fingers,5});
            if(delta)assert(engine.axis()==Physics::Axis::Vertical && delta*sign>0);
            total+=delta;
        }
        assert(total*sign>0);
    }
    // Placement jitter can initially move a centroid opposite the intended
    // straight swipe. The first admitted step must follow the established
    // path, with no fixed time gate or opposite-step carryover.
    for(int fingers:{3,4})for(int sign:{-1,1}){
        for(auto mode:{Physics::Mode::Linear,Physics::Mode::Automatic}){
            settings.three=settings.four=mode;engine.configure(settings);
            assert(engine.sample({9.0,.5,.5,fingers,5})==0);
            assert(engine.sample({9.01,.5-sign*.002,.5004,fingers,5})==0);
            int first=0;
            for(int i=1;i<=18;++i){
                const int delta=engine.sample({9.01+i*.01,.5+sign*i*.009,.5+.002*std::sin(i*.28),fingers,5});
                if(delta && !first)first=delta;
                if(delta)assert(engine.axis()==Physics::Axis::Horizontal && delta*sign>0);
            }
            assert(first*sign>0);
        }
    }
    // A short exploratory swipe followed by a reversal before classification
    // must recognize the new straight path without requiring the first path
    // to be cancelled by a long movement in the opposite direction.
    for(int fingers:{3,4})for(int sign:{-1,1}){
        settings.three=settings.four=Physics::Mode::Automatic;engine.configure(settings);
        engine.sample({9.5,.5,.5,fingers,5});
        for(int i=1;i<=3;++i)assert(engine.sample({9.5+i*.01,.5+sign*i*.007,.5,fingers,5})==0);
        int reverse=0;
        for(int i=1;i<=10;++i){
            const int delta=engine.sample({9.53+i*.01,.5+sign*(.021-i*.007),.5,fingers,5});
            assert(delta*sign<=0);
            if(delta)assert(engine.axis()==Physics::Axis::Horizontal);
            reverse+=delta;
        }
        assert(reverse*sign<0);
    }
    settings.threeLockAxis=settings.fourLockAxis=false;
    settings.threeVertical=settings.fourVertical=false;
    settings.three=Physics::Mode::Linear;settings.four=Physics::Mode::Circular;
    settings.invert=false;settings.flickHalfLife=0.18;
    engine.configure(settings);
    assert(engine.sample({10,0.2,0.5,3,9})==0);
    assert(engine.sample({10.01,0.31,0.5,3,9})==1); // Initial landing is bounded.
    assert(engine.sample({10.02,0.36,0.5,3,9})>1); // Sustained motion is responsive.
    assert(engine.sample({10.03,0.8,0.5,2,6})==0);
    assert(engine.sample({10.04,0.9,0.5,1,2})==0);
    assert(!engine.moving());
    assert(engine.sample({10.05,0,0,0,0})==0);
    assert(engine.moving() && engine.tick(10.07)>0); // Full lift starts the optional flick.
    assert(engine.sample({10.08,0.4,0.5,2,6})==0 && !engine.moving());
    // Partial contact release does not switch to the other configured gesture.
    engine.configure(settings);
    assert(engine.sample({11,0.2,0.5,4,9})==0);
    assert(engine.sample({11.01,0.2,0.5,3,6})==0);
    assert(engine.sample({11.02,0.3,0.5,3,6})==0);
    engine.sample({11.03,0,0,0,0});
    assert(engine.sample({11.04,0.3,0.5,3,6})==0);
    assert(engine.sample({11.05,0.4,0.5,3,6})==1);
    engine.sample({11.06,0.5,0.5,2,4});
    engine.sample({11.20,0.5,0.5,2,4});
    engine.sample({11.21,0,0,0,0});
    assert(!engine.moving()); // A lingering finger is a stop, not a flick.
    settings.three=Physics::Mode::Automatic;
    engine.configure(settings);
    engine.sample({12,0.1,0.5,3,1});
    assert(engine.sample({12.01,0.15,0.5,3,1})==0); // No buffered classification burst.
    assert(engine.sample({12.02,0.18,0.5,3,1})==1);
    // Equal displacement at slow speed is finer, but normal high-speed gain
    // is preserved. Fractional motion still accumulates into genuine steps.
    settings.three=Physics::Mode::Linear;settings.precisionGain=0.35;
    const auto run=[&](double dt,double gain) {
        settings.precisionGain=gain;engine.configure(settings);
        int total=0;
        for(int i=0;i<=20;++i)total+=engine.sample({13+i*dt,0.2+i*0.004,0.5,3,1});
        return total;
    };
    assert(run(0.05,0.35)<run(0.05,1.0));
    assert(run(0.004,0.35)==run(0.004,1.0));
    settings.three=Physics::Mode::Linear;settings.threeVertical=true;settings.precisionGain=1;
    engine.configure(settings);
    engine.sample({14,0.5,0.3,3,1});
    assert(engine.sample({14.01,0.5,0.33,3,1})>0);
    assert(engine.axis()==Physics::Axis::Vertical);
    assert(engine.sample({14.02,0.5,0.26,3,1})<0);
    settings.threeVertical=false;engine.configure(settings);
    engine.sample({15,0.5,0.3,3,1});
    assert(engine.sample({15.01,0.5,0.35,3,1})==0);
    assert(engine.axis()==Physics::Axis::Horizontal);
    // Reversal cannot emit old-direction fractional carryover. Inertia begins
    // only at lift and respects the enabled decay setting.
    settings.three=Physics::Mode::Linear;settings.flickHalfLife=0.28;
    engine.configure(settings);
    engine.sample({15.2,0.2,0.5,3,1});
    assert(engine.sample({15.21,0.3,0.5,3,1})>0);
    assert(engine.sample({15.22,0.4,0.5,3,1})>0);
    assert(engine.sample({15.23,0.35,0.5,3,1})<0 && !engine.moving());
    assert(engine.tick(15.235)==0);
    engine.sample({15.24,0,0,0,0});
    assert(engine.moving() && engine.tick(15.26)<0);
    settings.flickHalfLife=0;engine.configure(settings);
    engine.sample({15.3,0.2,0.5,3,1});
    engine.sample({15.31,0.3,0.5,3,1});engine.sample({15.32,0.4,0.5,3,1});
    engine.sample({15.33,0,0,0,0});
    assert(!engine.moving() && engine.tick(15.35)==0);
    // Shared horizontal and rotary motion starts quickly and keeps the
    // admitted horizontal direction when the arc subsequently turns.
    settings.three=Physics::Mode::Combined;settings.threeVertical=true;settings.threeLockAxis=true;
    settings.precisionGain=.35;settings.invert=false;settings.flickHalfLife=0.28;
    for(int sign:{-1,1}) {
        engine.configure(settings);int total=0,first=-1;
        for(int i=0;i<22;++i){const auto delta=engine.sample({16+i*.01,.5+sign*i*.004,.5,3,1});if(delta && first<0)first=i;assert(delta*sign>=0);total+=delta;}
        assert(first>=0 && first<9 && total*sign>0);
        const double origin=.5+sign*21*.004;bool rotated=false;
        for(int i=1;i<=45;++i){const double angle=i*.07;const int delta=engine.sample({16.21+i*.01,origin+sign*.12*std::sin(angle),.5+.12*(1-std::cos(angle)),3,1});
            if(engine.axis()==Physics::Axis::Circular)rotated=true;assert(delta*sign>=0);}
        assert(rotated);
        int reversal=0;for(int i=1;i<22;++i){const double angle=(45-i)*.07;reversal+=engine.sample({16.66+i*.01,origin+sign*.12*std::sin(angle),.5+.12*(1-std::cos(angle)),3,1});}
        assert(reversal*sign<0);
    }
    // Slow micro-movement accumulates to whole frames with no burst or flick.
    engine.configure(settings);int fine=0;
    for(int i=0;i<55;++i){const auto delta=engine.sample({17+i*.025,.4+i*.001,.5,3,3});assert(delta>=0 && delta<=1);fine+=delta;}
    assert(fine>0);engine.sample({18.38,0,0,0,0});assert(!engine.moving());
    // A slow arc initially pointing up/down must establish the rotary route
    // before a vertical one-shot command can be emitted.
    for(int sign:{-1,1}) {
        engine.configure(settings);int total=0,first=-1;
        for(int i=0;i<=180;++i){const double angle=i*.007;
            const int delta=engine.sample({20+i*.012,.5+.12*(1-std::cos(angle)),.5+sign*.12*std::sin(angle),3,8});
            if(delta){assert(engine.axis()==Physics::Axis::Circular);if(first<0)first=i;}
            total+=delta;
        }
        assert(total*sign>0 && first>=0 && first<=34);
    }
    for(int sign:{-1,1}) {
        engine.configure(settings);int total=0;
        for(int i=0;i<=50;++i){const int delta=engine.sample({22+i*.02,.5+.0001*std::sin(i*.2),.4+sign*i*.001,3,8});
            if(delta)assert(engine.axis()==Physics::Axis::Vertical && delta*sign>0);total+=delta;}
        assert(total*sign>0);
    }
    // A vertical stroke with lateral finger-placement noise must still admit
    // for both finger counts and directions, including precision-speed input.
    settings.four=Physics::Mode::Combined;settings.fourVertical=true;settings.fourLockAxis=true;
    for(int fingers:{3,4})for(int sign:{-1,1})for(double speed:{.0008,.0014,.003,.006})
        for(double amplitude:{.0001,.0005,.001})for(double drift:{0.,.06,.12})for(double phase:{0.,1.,2.}) {
            engine.configure(settings);int total=0;
            for(int i=0;i<60;++i) {
                const double y=sign*i*speed;
                const auto delta=engine.sample({30+i*.008,.5+y*drift+amplitude*(std::sin(i*.5+phase)-std::sin(phase)),.5+y,fingers,1});
                if(delta)assert(engine.axis()==Physics::Axis::Vertical && delta*sign>0);
                total+=delta;
            }
            assert(total*sign>0);
        }
    // Stronger oscillation is especially common when slowly re-positioning a
    // fourth finger. Preserve eventual vertical admission instead of stalling.
    for(int fingers:{3,4})for(int sign:{-1,1})for(double phase:{0.,1.,2.}) {
        engine.configure(settings);int total=0;
        for(int i=0;i<60;++i) {
            const auto delta=engine.sample({31+i*.008,.5+.002*(std::sin(i*.5+phase)-std::sin(phase)),.5+sign*i*.0008,fingers,2});
            if(delta)assert(engine.axis()==Physics::Axis::Vertical && delta*sign>0);
            total+=delta;
        }
        assert(total*sign>0);
    }
    // Slow left/right reversals stay linear through small lateral noise.
    for(int sign:{-1,1}) {
        engine.configure(settings);int first=0,back=0,firstBack=-1;
        for(int i=0;i<=60;++i){const int delta=engine.sample({23+i*.025,.5+sign*i*.0009,.5+.0003*std::sin(i*.4),3,8});
            assert(delta*sign>=0);if(delta){assert(engine.axis()==Physics::Axis::Horizontal);if(!first)first=i;}}
        assert(first>0 && first<=12);
        for(int i=1;i<=60;++i){const int delta=engine.sample({24.5+i*.025,.5+sign*(60-i)*.0009,.5+.0003*std::sin((60+i)*.4),3,8});
            assert(delta*sign<=0);if(delta){assert(engine.axis()==Physics::Axis::Horizontal);if(firstBack<0)firstBack=i;}back+=delta;}
        assert(back*sign<0 && firstBack>0 && firstBack<=5);
    }
    // Small radius variations change the local tangent of a slow rotation.
    // They must not reverse the jog direction, while a deliberate traversal
    // of the same arc in reverse still changes it at precision speed.
    settings.three=Physics::Mode::Circular;
    for(int sign:{-1,1}) {
        engine.configure(settings);int forward=0,backward=0;
        for(int i=0;i<600;++i){const double angle=sign*i*.007,radius=.12+.0004*std::sin(i*.7);
            const int delta=engine.sample({30+i*.02,.5+radius*std::cos(angle),.5+radius*std::sin(angle),3,8});
            assert(delta*sign<=0);forward+=delta;}
        for(int i=1;i<240;++i){const int point=599-i;const double angle=sign*point*.007,radius=.12+.0004*std::sin(point*.7);
            const int delta=engine.sample({41.98+i*.02,.5+radius*std::cos(angle),.5+radius*std::sin(angle),3,8});backward+=delta;}
        assert(forward*sign<0 && backward*sign>0);
    }
    // A pause between arcs preserves direction and cannot initiate a flick.
    for(int sign:{-1,1}) {
        engine.configure(settings);int forward=0,resumed=0,reverse=0;
        const auto point=[&](double time,double angle,double jitter=0.) {
            return engine.sample({time,.5+(.12+jitter)*std::cos(angle),.5+(.12+jitter)*std::sin(angle),3,8});
        };
        for(int i=0;i<=160;++i)forward+=point(50+i*.02,sign*i*.007);
        for(int i=1;i<=80;++i)assert(point(53.2+i*.02,sign*160*.007,.0004*std::sin(i*.7))==0);
        for(int i=1;i<=160;++i){const int delta=point(54.8+i*.02,sign*(160+i)*.007);assert(delta*sign<=0);resumed+=delta;}
        for(int i=1;i<=160;++i)reverse+=point(58+i*.02,sign*(320-i)*.007);
        assert(forward*sign<0 && resumed*sign<0 && reverse*sign>0);
    }
    // A human horizontal reversal often has some vertical drift at each
    // turnaround. That alone must never promote it into continuous rotation.
    settings.three=Physics::Mode::Combined;settings.threeVertical=true;settings.threeLockAxis=true;
    engine.configure(settings);int changes=0,previousDirection=0;
    for(int i=0;i<1200;++i) {
        const double angle=.785398+i*.014;
        const int delta=engine.sample({65+i*.025,.5+.17*std::cos(angle),.5+.025*std::sin(angle+.3)+.0012*std::sin(i*.7),3,8});
        if(!delta)continue;
        assert(engine.axis()==Physics::Axis::Horizontal);
        if(previousDirection*delta<0)++changes;
        previousDirection=delta>0?1:-1;
    }
    assert(changes>=5);
    // Slow, differently sized noisy circles begin as a short horizontal
    // swipe, then become rotary before the tangent reverses horizontally.
    settings.four=Physics::Mode::Combined;settings.fourVertical=true;settings.fourLockAxis=true;
    for(int sign:{-1,1})for(double radius:{.02,.04,.08,.12})for(double speed:{.006,.02,.05}) {
        engine.configure(settings);int frames=0;bool rotary=false;
        for(int i=0;i<int(18.84/speed);++i) {
            const double angle=1.5707963267948966+sign*i*speed;
            const double r=radius+.0015*std::sin(i*.7);
            const int delta=engine.sample({70+i*.025,.5+r*std::cos(angle),.5+r*std::sin(angle)*1.05,4,8});
            assert(delta*sign<=0);frames+=delta;
            if(delta && engine.axis()==Physics::Axis::Circular)rotary=true;
        }
        assert(rotary && frames*sign<0);
    }
    settings.three=Physics::Mode::Combined;
    // Four fingers can momentarily be reported as three. Resume the same
    // identities without replaying the displaced centroid or changing routes.
    settings.four=Physics::Mode::Combined;
    engine.configure(settings);
    engine.sample({27,.4,.5,4,12});
    assert(engine.sample({27.01,.42,.5,4,12})>0);
    assert(engine.sample({27.02,.6,.5,3,9})==0);
    assert(engine.sample({27.03,.43,.5,4,12})==0);
    assert(engine.sample({27.04,.45,.5,4,12})>0 && engine.axis()==Physics::Axis::Horizontal);
    // A reported fourth contact may arrive before its pressed state.
    engine.configure(settings);Physics::Sample pendingFourth{60,.4,.5,3,9};pendingFourth.rawContacts=4;
    assert(engine.sample(pendingFourth)==0);
    pendingFourth.time=60.01;pendingFourth.x=.42;assert(engine.sample(pendingFourth)==0);
    pendingFourth.time=60.02;pendingFourth.fingers=4;pendingFourth.identity=12;assert(engine.sample(pendingFourth)==0);
    pendingFourth.time=60.03;pendingFourth.x=.44;assert(engine.sample(pendingFourth)>0);
    Unbound::TrackpadWheelLifecycle wheel;
    wheel.configure(true,false);
    wheel.observe(2,16);assert(!wheel.suppress(16,false));
    wheel.observe(3,16.01);assert(wheel.suppress(16.01,false));
    wheel.observe(2,16.02);assert(wheel.suppress(17,false));
    wheel.observe(1,17.1);assert(wheel.suppress(18,false));
    wheel.observe(0,18.1);assert(wheel.suppress(18.15,true));
    assert(!wheel.suppress(18.3,true));
    assert(wheel.suppressedFingers(18.3,true,true)==3);
    assert(!wheel.suppressedFingers(18.3,false,false));
    wheel.observe(2,18.31);assert(!wheel.suppress(18.31,false));
    assert(!wheel.suppressedFingers(18.32,true,true));
    wheel.observe(0,18.4);
    wheel.observe(4,19);wheel.observe(3,19.1);assert(!wheel.suppress(19.1,false));
    std::puts("Trackpad physics fixtures passed");
}
