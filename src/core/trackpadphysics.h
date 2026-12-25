// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Unbound {
// Platform-independent gesture recognition, fractional jog accumulation and
// time-based flick decay. Samples and returned deltas use monotonic seconds.
class TrackpadPhysics {
public:
    enum class Mode { Off, Linear, Circular, Automatic, Combined };
    enum class Axis { Horizontal,Vertical,Circular };
    struct Settings {
        Mode three=Mode::Combined, four=Mode::Off;
        double linearSensitivity=180, circularSensitivity=18;
        double flickHalfLife=0.28;
        double precisionGain=0.35;
        bool invert=false;
        bool threeVertical=false,fourVertical=false,threeLockAxis=false,fourLockAxis=false;
    };
    struct Sample {double time=0,x=0,y=0;int fingers=0;std::uint64_t identity=0;
        std::array<float,8> monitorPoints{};int monitorCount=0;int rawContacts=0;};
    explicit TrackpadPhysics(Settings settings):settings(settings) {}
    void configure(Settings value) {settings=value;stop();}
    void stop() {active=false;coasting=false;releasing=false;motionOwned=false;observedCount=0;fraction=0;velocity=0;}
    bool moving() const {return coasting;}
    double frameRate() const{return std::abs(velocity);}
    bool combined() const{return gestureMode==Mode::Combined;}
    Axis axis() const {return selected==Mode::Circular?Axis::Circular:linearAxis;}
    int sample(const Sample &next, bool verticalDrag=false) {
        if(!std::isfinite(next.time) || !std::isfinite(next.x) || !std::isfinite(next.y)){stop();return 0;}
        const auto configured=next.fingers==3?settings.three:next.fingers==4?settings.four:Mode::Off;
        // The hold key starts a new motion segment. Recognize a turn even in
        // a swipe-only profile, without changing gesture bindings or settings.
        const auto mode=verticalDrag && configured!=Mode::Off ? Mode::Automatic : configured;
        if(next.fingers==0) {
            if(active) {
                active=false;
                const auto releaseTime=releasing?releaseBegan:next.time;
                coasting=settings.flickHalfLife>0 && releaseTime>=last.time && releaseTime-last.time<0.08 &&
                    next.time>=releaseTime && next.time-releaseTime<0.12 && std::abs(velocity)>12;
                lastTick=next.time;
                if(!coasting)stop();
            }
            releasing=false;motionOwned=false;observedCount=0;
            return 0;
        }
        const int previousCount=observedCount;
        observedCount=next.fingers;
        // A temporarily missing contact can reappear with the exact same
        // identity. Resume only that gesture, re-anchored to avoid a jump.
        if(releasing && active && next.fingers==last.fingers && next.identity==last.identity &&
           next.time>=releaseBegan && next.time-releaseBegan<=0.045) {
            releasing=false;last=next;headingX=headingY=0;haveHeading=false;
            velocity=0;oppositeTurn=0;oppositeLinear=0;oppositeHeadings=0;rotaryReversal=false;
            return 0;
        }
        // Once contacts start lifting, the remaining fingers are still part of
        // the same gesture. Freeze motion unless the same contacts recover; never reinterpret
        // a shrinking four-finger gesture as three or a three as two.
        if(releasing || (previousCount>=3 && next.fingers<previousCount) ||
           (motionOwned && (next.fingers!=previousCount || next.identity!=last.identity))) {
            if(!releasing){releasing=true;releaseBegan=next.time;}
            if(next.time-releaseBegan>=0.12){velocity=0;fraction=0;}
            return 0;
        }
        // A new contact after a completed release brakes the preceding flick.
        // An expanding contact set before any motion is admitted re-anchors.
        if(coasting || mode==Mode::Off || !active || next.identity!=last.identity || next.fingers!=last.fingers ||
           next.time<=last.time || next.time-last.time>0.15) {
            stop();observedCount=next.fingers;
            if(mode!=Mode::Off)begin(next,mode);
            return 0;
        }
        const double dt=next.time-last.time;
        const double dx=next.x-last.x,dy=next.y-last.y;
        last=next;
        const double distance=std::hypot(dx,dy);
        if(distance>=0.00015)lastMovement=next.time;
        // A fourth reported contact may still be transitioning into a pressed
        // state. Delay only this ambiguous admission, never an owned gesture.
        if(!motionOwned && next.fingers==3 && next.rawContacts==4 &&
           settings.four!=Mode::Off && next.time-beganAt<0.045) {
            headingX=headingY=0;haveHeading=false;
            return 0;
        }
        if(distance>0.2){stop();observedCount=next.fingers;begin(next,mode);return 0;}
        path+=distance;travelX+=dx;travelY+=dy;
        maxTravelX=std::max(maxTravelX,std::abs(travelX));maxTravelY=std::max(maxTravelY,std::abs(travelY));
        const bool verticalEnabled=verticalDrag || (next.fingers==3?settings.threeVertical:settings.fourVertical);
        const bool lockAxis=!verticalDrag && (next.fingers==3?settings.threeLockAxis:settings.fourLockAxis);
        if(!axisChosen && selected==Mode::Linear && verticalEnabled && path>=0.012) {
            linearAxis=std::abs(travelY)>std::abs(travelX)?Axis::Vertical:Axis::Horizontal;axisChosen=true;
        }
        headingX+=dx;headingY+=dy;
        double turn=0,turnInterval=dt;
        const double headingDistance=selected==Mode::Circular || (gestureMode==Mode::Combined && selected==Mode::Linear && linearAxis==Axis::Horizontal)?0.012:0.003;
        const bool newChord=std::hypot(headingX,headingY)>=headingDistance;
        if(newChord) {
            const double heading=std::atan2(headingY,headingX);
            if(haveHeading) {
                const double difference=std::remainder(heading-lastHeading,2*pi);
                // A near-180-degree change is a reversal, not half a wheel turn.
                if(std::abs(difference)>pi*0.75){
                    turnCount=0;oppositeTurn=0;oppositeHeadings=0;rotaryReversal=true;
                    if(gestureMode==Mode::Combined && selected==Mode::Circular){fraction=0;velocity=0;}
                    if(selected!=Mode::Linear){velocity=0;fraction=0;}
                    if(selected==Mode::Automatic){
                        path=std::hypot(headingX,headingY);travelX=headingX;travelY=headingY;
                        maxTravelX=std::abs(travelX);maxTravelY=std::abs(travelY);
                    }
                }
                else {
                    turn=-difference; // Trackpad Y points up; clockwise is forward.
                    turns[turnCount++%turns.size()]=turn;
                }
            }
            if(haveHeading)turnInterval=std::max(dt,next.time-lastHeadingTime);
            lastHeadingTime=next.time;lastHeading=heading;haveHeading=true;headingX=headingY=0;
        }
        double motion=0,admissionInterval=0;
        bool admittedMotion=false;
        double curve=0,absoluteCurve=0;
        const auto available=std::min(turnCount,turns.size());
        for(std::size_t i=0;i<available;++i){curve+=turns[i];absoluteCurve+=std::abs(turns[i]);}
        double recentCurve=0,recentAbsolute=0;
        const auto recent=std::min(available,std::size_t(6));
        for(std::size_t i=0;i<recent;++i){const auto value=turns[(turnCount-1-i)%turns.size()];recentCurve+=value;recentAbsolute+=std::abs(value);}
        const double efficiency=path>0?std::hypot(travelX,travelY)/path:0;
        const bool lateralExcursion=maxTravelY>=std::max(0.006,0.40*maxTravelX);
        const bool continuingArc=recent>=2 && path>=0.025 && lateralExcursion && efficiency<0.995 &&
            std::abs(recentCurve)>=0.22 && std::abs(recentCurve)>=0.65*recentAbsolute;
        // When a previously horizontal swipe reaches a clearly vertical
        // tangent, the path has bent even if noisy local turns canceled.
        const bool verticalTangent=newChord && haveHeading && path>=0.022 && lateralExcursion &&
            efficiency<0.997 && std::abs(std::sin(lastHeading))>=0.80;
        // A mapped directional edit must survive small bends in an ordinary
        // swipe. Require consistent curvature and real loss of straight-line
        // efficiency before committing the circular route. Free jog retains
        // the existing tactile recognition constants.
        const bool axisCorridor=std::min(maxTravelX,maxTravelY)<0.004 && efficiency>=0.97;
        const bool curved=available>=(lockAxis?4u:3u) && path>=0.015 && std::abs(curve)>=(lockAxis?0.26:0.18) &&
            std::abs(curve)>=(lockAxis?0.85:0.75)*absoluteCurve && (!lockAxis || (efficiency<0.992 && !axisCorridor));
        if(gestureMode==Mode::Combined && selected==Mode::Automatic) {
            // Admit small deliberate strokes without waiting for the long six-way
            // classifier. A vertical stroke wins only with clear dominance.
            const bool verticalCorridor=verticalEnabled && std::abs(travelY)>3.0*std::abs(travelX) &&
                maxTravelX<=std::max(0.003,0.20*maxTravelY) && efficiency>=0.70;
            const bool coherentArc=available>=2 && std::abs(curve)>=0.065 &&
                std::abs(curve)>=0.80*absoluteCurve;
            const bool vertical=verticalCorridor && std::abs(travelY)>=0.017 && !coherentArc;
            // A slow, coherently bending arc can start nearly vertical. Its
            // direction is established spatially before a one-shot vertical
            // command, even if its chord still looks almost straight.
            const bool initialArc=available>=3 && path>=0.018 && std::abs(curve)>=0.16 &&
                std::abs(curve)>=0.9*absoluteCurve && std::min(maxTravelX,maxTravelY)>=0.0015;
            const bool rotaryExcursion=!verticalCorridor || (maxTravelX>=0.003 && maxTravelX>=0.10*maxTravelY);
            if(!vertical && rotaryExcursion && (curved || initialArc)){
                selected=Mode::Circular;
                const double admittedTurn=turn*curve>0?turn:std::copysign(std::min(std::abs(curve),0.06),curve);
                motion=admittedTurn*settings.circularSensitivity;admittedMotion=true;
            }
            else if(path>=0.006 && (vertical || std::abs(travelX)>1.35*std::abs(travelY))) {
                selected=Mode::Linear;linearAxis=vertical?Axis::Vertical:Axis::Horizontal;axisChosen=true;
                motion=(vertical?travelY:travelX)*settings.linearSensitivity;admissionInterval=next.time-beganAt;
                admittedMotion=!vertical;
            }
        } else if(gestureMode==Mode::Combined && selected==Mode::Linear && linearAxis==Axis::Horizontal && (continuingArc || verticalTangent)) {
            // A horizontal stroke can become a circle. Keep the direction the
            // editor was already moving, regardless of which side of the arc
            // the fingers started on. Reversing the rotation reverses motion.
            const double initial=lastDirection?lastDirection:(travelX<0?-1:1);
            const double arcTurn=continuingArc?recentCurve:-initial*std::sin(lastHeading);
            circularSign=initial*arcTurn<0?-1:1;
            selected=Mode::Circular;velocity=0;fraction=0;motion=0;rotationDirection=initial;oppositeTurn=0;
        } else if(selected==Mode::Automatic) {
            if(curved) {
                selected=Mode::Circular;motion=0;
            } else if((lockAxis && path>=0.032 && efficiency>=0.985 && std::abs(curve)<0.09) ||
                      (path>=(lockAxis?0.045:0.035) && (!lockAxis || (efficiency>=0.94 && std::abs(curve)<0.16) || axisCorridor))) {
                selected=Mode::Linear;motion=0;
                linearAxis=verticalEnabled && std::abs(travelY)>std::abs(travelX)?Axis::Vertical:Axis::Horizontal;axisChosen=true;
            }
        } else if(selected==Mode::Circular)motion=turn*settings.circularSensitivity*circularSign;
        else if(mode==Mode::Automatic && curved && (!lockAxis || !motionOwned)) {
            // A wide arc may begin almost straight. Follow the sustained bend
            // when it becomes clear, without replaying prior displacement.
            selected=Mode::Circular;velocity=0;fraction=0;motion=turn*settings.circularSensitivity;
        } else if(!verticalEnabled || axisChosen)motion=(linearAxis==Axis::Vertical?dy:dx)*settings.linearSensitivity;
        if(!motionOwned && selected==Mode::Linear){
            const double net=linearAxis==Axis::Vertical?travelY:travelX;
            if(std::abs(net)<0.003 || motion*net<0)motion=0;
        }
        // Rotary direction survives small opposite-heading fluctuations. A
        // deliberate reversal accumulates angular displacement, independent of
        // speed, and discards the former direction's fractional remainder.
        if(selected==Mode::Circular && motion==0 && next.time-lastMovement>0.10) {
            // A stationary pause must not carry tentative reversal evidence.
            oppositeTurn=0;oppositeHeadings=0;velocity=0;
        }
        if(selected==Mode::Circular && motion!=0) {
            const int direction=motion>0?1:-1;
            if(rotationDirection && direction!=rotationDirection) {
                oppositeTurn+=motion/settings.circularSensitivity;
                ++oppositeHeadings;
                // A tangent flip followed by coherent motion is evidence of
                // reversal. Ordinary wobble needs three independent chords.
                const bool confirmed=rotaryReversal
                    ? oppositeHeadings>=2 && std::abs(oppositeTurn)>=0.10
                    : oppositeHeadings>=3 && std::abs(oppositeTurn)>=0.22;
                if(!confirmed)motion=0;
                else {
                    rotationDirection=direction;
                    oppositeTurn=0;oppositeHeadings=0;rotaryReversal=false;
                    fraction=0;velocity=0;admittedMotion=true;
                }
            } else {
                rotationDirection=direction;
                if(oppositeTurn!=0) {
                    const double remaining=oppositeTurn+motion/settings.circularSensitivity;
                    if(remaining*oppositeTurn>0)oppositeTurn=remaining;
                    else {oppositeTurn=0;oppositeHeadings=0;}
                }
            }
        }
        if(gestureMode==Mode::Combined && selected==Mode::Linear && linearAxis==Axis::Horizontal && motion!=0 && lastDirection) {
            const int direction=motion>0?1:-1;
            if(direction!=lastDirection) {
                oppositeLinear+=motion/settings.linearSensitivity;
                if(std::abs(oppositeLinear)<0.003)motion=0;
                else {
                    lastDirection=direction;motion=oppositeLinear*settings.linearSensitivity;
                    oppositeLinear=0;fraction=0;velocity=0;admittedMotion=true;
                    // A confirmed straight reversal starts a new chord, so
                    // its previous stroke cannot masquerade as curvature.
                    path=travelX=travelY=maxTravelX=maxTravelY=0;
                    headingX=headingY=0;haveHeading=false;turnCount=0;
                }
            } else oppositeLinear=0;
        }
        // Slow motion uses a continuous lower gain for single-frame control.
        // Faster motion reaches the original sensitivity without a speed jump.
        const auto motionInterval=admissionInterval>0?admissionInterval:(selected==Mode::Circular?turnInterval:dt);
        const auto rate=std::abs(motion)/motionInterval;
        const auto x=std::clamp((rate-12.0)/88.0,0.0,1.0);
        const auto gain=std::clamp(settings.precisionGain,0.1,1.0);
        motion*=gain+(1-gain)*x*x*(3-2*x);
        // Deliberately admitted or reversed jog motion earns its first frame
        // even at precision gain. Subsequent motion is
        // still fractional and speed-sensitive.
        if(admittedMotion && motion!=0)motion=std::copysign(std::max(1.0,std::abs(motion)),motion);
        if(settings.invert)motion=-motion;
        // The first admitted movement is limited to one increment. Placement
        // noise or the initial classification boundary cannot create a burst.
        if(!motionOwned)motion=std::clamp(motion,-1.0,1.0);
        const double instantaneous=std::clamp(motion/motionInterval,-600.0,600.0);
        // Reverse motion must override the previous velocity immediately.
        const double weight=1-std::exp(-dt/0.035);
        // Sub-frame jitter cancels naturally. A definite reversal drops the
        // residual from the previous direction without discarding fine motion.
        if(motion*fraction<0 && std::abs(motion)>=0.25)fraction=0;
        if(instantaneous*velocity<0)velocity=instantaneous;
        else velocity+=(instantaneous-velocity)*weight;
        const auto delta=emitMotion(motion);
        if(delta)lastDirection=(delta>0)!=settings.invert?1:-1;
        motionOwned=motionOwned || delta!=0;
        return delta;
    }
    int tick(double time) {
        if(!coasting)return 0;
        const double dt=time-lastTick;
        if(!std::isfinite(dt) || dt<0 || dt>0.12){stop();return 0;}
        lastTick=time;
        const double decay=std::log(2.0)/settings.flickHalfLife;
        const auto nextVelocity=velocity*std::exp(-decay*dt);
        const int delta=emitMotion((velocity-nextVelocity)/decay);
        velocity=nextVelocity;
        if(std::abs(velocity)<1)stop();
        return delta;
    }
private:
    static constexpr double pi=3.14159265358979323846;
    Settings settings;
    Sample last;
    Mode selected=Mode::Off,gestureMode=Mode::Off;
    int circularSign=1,lastDirection=0,rotationDirection=0;
    double oppositeTurn=0,oppositeLinear=0;
    int oppositeHeadings=0;bool rotaryReversal=false;
    Axis linearAxis=Axis::Horizontal;bool axisChosen=false;double travelX=0,travelY=0,maxTravelX=0,maxTravelY=0;
    bool active=false,coasting=false,haveHeading=false,releasing=false,motionOwned=false;
    int observedCount=0;
    double releaseBegan=0,beganAt=0,lastMovement=0;
    double path=0,headingX=0,headingY=0,lastHeading=0,lastHeadingTime=0;
    // Keep enough spatial heading changes to identify a slowly traversed
    // wide arc; a short sample-count window loses its accumulated curvature.
    std::array<double,24> turns{};
    std::size_t turnCount=0;
    double velocity=0,fraction=0,lastTick=0;
    void begin(const Sample &sample,Mode mode) {
        active=true;gestureMode=mode;selected=mode==Mode::Combined?Mode::Automatic:mode;last=sample;beganAt=lastMovement=sample.time;haveHeading=false;circularSign=1;lastDirection=0;rotationDirection=0;oppositeTurn=oppositeLinear=0;oppositeHeadings=0;rotaryReversal=false;
        path=headingX=headingY=lastHeading=travelX=travelY=maxTravelX=maxTravelY=0;turnCount=0;
        linearAxis=Axis::Horizontal;axisChosen=false;
    }
    int emitMotion(double motion) {
        fraction+=motion;
        // Discard excessive backlog rather than letting the playhead continue
        // moving after a stalled GUI or a touch-down brake.
        fraction=std::clamp(fraction,-120.0,120.0);
        const int whole=static_cast<int>(fraction);
        fraction-=whole;
        return whole;
    }
};
}
