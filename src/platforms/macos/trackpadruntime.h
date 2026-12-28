// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadhardware.h"
#include "trackpadjogdelivery.h"
#include "trackpadtimelinepinch.h"
#include "trackpadcommandrouter.h"
#include "trackpadaudiooperation.h"
#include "trackpadplaybacksession.h"
#include "trackpadkeyboardmode.h"
#include "trackpadhaptics.h"
#include "trackpadmousedrag.h"
#include "../../core/trackpadpreferences.h"
#include "../../core/gesturespeed.h"
#include "../../core/clipcolorselector.h"
#include "../../core/clipcolorgesture.h"
#include "../../core/trackpadcontactevidence.h"
#include "../../core/diagnostics.h"
#include <QApplication>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QTimer>
#include <memory>

namespace Unbound {
// Coordinates the persistent trackpad settings, contact source and native jog
// delivery. A single timer is active only while batching motion or coasting.
class TrackpadRuntime : public QObject {
public:
    TrackpadRuntime(std::shared_ptr<TrackpadPreferences> preferences,QObject *parent)
        :QObject(parent),preferences(std::move(preferences)),physics(this->preferences->value().motion),hardware(this),continuous(this),playback(this) {
        timer.setInterval(16);timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,[this]{flush();});
        hardware.frames=[this](const auto *frames,std::size_t count){receive(frames,count);};
        this->preferences->changed=[this](auto){refresh();};
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState){refresh();});
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{cancel();hardware.stop();});
        QTimer::singleShot(0,this,[this]{refresh();});
    }
    std::function<bool()> heldEditActive;
    std::function<GestureSpeed::Action()> heldEditSpeed;
    GestureSpeed::Action gestureSpeedAction() const {
        if(!contactCount || blockedUntilLift || mouseDrag.vertical() || !gestureRouted)return GestureSpeed::Action::None;
        if(heldGesture && (!heldEditActive || !heldEditActive()))return GestureSpeed::Action::None;
        return speed.active();
    }
    std::function<bool(int)> heldEditMotion;
    std::function<void()> finishHeldEdit;
    std::function<bool(const QKeySequence &)> isExtendEditShortcut;
    std::function<bool()> openClipColorSelector;
    void beginSelector() {
        const bool existingContact = contactCount > 0;
        const bool paused = playback.pausedForInput();
        cancel(!paused);
        blockedUntilLift = existingContact;
        hardware.capturePicker(true);
        const auto selector=ClipColorSelector::active();
        picker.begin(preferences->value().motion,selector && selector->flickEnabled());
        playback.discover();
        playback.begin();
    }
    void endSelector(bool resume) {
        hardware.capturePicker(false);
        blockedUntilLift |= contactCount > 0;
        contactCount = 0;
        playback.finish(resume);
    }
    bool isStopControl(QObject *receiver) const { return playback.isStopControl(receiver); }
    bool selectorOwnsWheel(const QWheelEvent &event) {
        if (event.source() == Qt::MouseEventNotSynthesized) return false;
        return hardware.suppressWheel(true, event.phase() == Qt::ScrollMomentum) != 0;
    }
    bool editingGestureActive() const {return contactCount>0 && (continuousGesture || heldGesture || mouseDrag.active());}
    bool selectKeyboardMode(const QString &id){if(!preferences->value().enabled)return false;cancel();return keyboardMode.select(id); }
    ~TrackpadRuntime() override {preferences->changed={};if(qApp)qApp->removeEventFilter(this);cancel();hardware.stop();}
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    TrackpadPhysics physics;
    TrackpadHardware hardware;
    TrackpadHaptics haptics;bool hapticEnabled=false;
    TrackpadMouseDrag mouseDrag;TrackpadPhysics::Sample previousContact;TrackpadDragMotion::Contact dragContact;double linearSensitivity=180;
    TrackpadTimelinePinch pinch;
    bool pinchEnabled=false;
    TrackpadCommandRouter commands;
    TrackpadContinuousOperation continuous;
    TrackpadPlaybackSession playback;
    TrackpadKeyboardMode keyboardMode;
    TrackpadFrameJog frameSteps;
    GestureSpeed::Motion speed;
    bool playbackGesture=false,monitorCoasting=false,lastRouteJog=false;
    using Operation=MacSpeedEditorNativeOperation::Operation;
    Operation activeOperation=Operation::Invalid;
    QTimer timer;
    TrackpadContactEvidence contactEvidence;
    bool deliveryQueued=false;
    int pending=0,pendingContinuous=0;
    QString pendingCommand;
    bool gestureRouted=false,assignmentsActive=false,heldGesture=false,pendingHeld=false,routeLogged=false;
    int contactCount=0;
    ClipColorGesture picker;
    bool blockedUntilLift=false,continuousGesture=false;
    int nativeMoveKey=0;
    QString lastFailure,gesturePage,monitorAction,monitorDirection;
    QString bindingSource,dragFailure;
    void cancel(bool stopPlayback=true){speed.reset();mouseDrag.finish(false);timer.stop();keyboardMode.finish();if(stopPlayback)playback.finish(false);playbackGesture=false;monitorCoasting=false;continuous.finish();pending=0;pendingContinuous=0;continuousGesture=false;activeOperation=Operation::Invalid;pendingCommand.clear();contactCount=0;gestureRouted=false;heldGesture=false;physics.stop();commands.end();contactEvidence.reset();}
    void prepareExtendEdit(){
        // A native Extend Edit must start with the current trim compound
        // committed. Flush the admitted increments before the native shortcut
        // event, then re-anchor subsequent contact motion to the new selection.
        if(pendingContinuous || pending)flush();
        continuous.finish();
        if(finishHeldEdit && heldEditActive && heldEditActive())finishHeldEdit();
        pending=0;pendingContinuous=0;pendingCommand.clear();
        continuousGesture=false;heldGesture=false;gestureRouted=false;activeOperation=Operation::Invalid;
        if(playbackGesture){playback.finish(false);playbackGesture=false;}
        monitorCoasting=false;lastRouteJog=false;physics.stop();commands.end();timer.stop();
        logEvent("trackpad.edit-chord.prepared",{{"command","editNudgeTrimStepExtendEdit"},{"fingers",contactCount}});
    }
    bool eventFilter(QObject *receiver,QEvent *event) override {
        if(event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease) {
            auto &key=*static_cast<QKeyEvent *>(event);
            if(mouseDrag.active() && key.key()==Qt::Key_Escape && event->type()!=QEvent::KeyRelease) {
                event->accept();
                if(event->type()==QEvent::KeyPress) {
                    blockedUntilLift=true;
                    cancel();
                }
                return true;
            }
            const bool vertical=mouseDrag.vertical();
            if(contactCount && gestureRouted && nativeMoveKey && key.key()==nativeMoveKey &&
               !key.isAutoRepeat() && (event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease)) {
                const bool held=event->type()==QEvent::KeyPress;
                if(held && continuousGesture && activeOperation==Operation::Move) {
                    if(pendingContinuous) {
                        const auto error=continuous.move(std::exchange(pendingContinuous,0),activeOperation,
                            [this]{return commands.nativeEditUnchanged();},commands.clips());
                        if(!error.isEmpty()){dragFailed(error);return true;}
                    }
                    continuous.finish();
                    continuousGesture=false;
                    activeOperation=Operation::Invalid;
                } else if(!held && mouseDrag.active()) {
                    const auto error=mouseDrag.finish();
                    if(!error.isEmpty()){dragFailed(error);return true;}
                }
                speed.reset();
                commands.begin(contactCount,physics.combined(),nativeMoveKey,held);
                routeLogged=false;
                monitorDirection.clear();
                monitorAction=held?"Vertical Clip Drag":"Drag Selected Clips";
                return true;
            }
            if(mouseDrag.handleKey(key)) {
                if(mouseDrag.active() && vertical!=mouseDrag.vertical()) {
                    // Start a fresh motion segment with the same fingers and mouse press.
                    speed.reset();
                    physics.stop();
                    physics.sample(previousContact,mouseDrag.usesVerticalInput());
                    monitorAction=mouseDrag.vertical()?"Vertical Clip Drag":"Drag Selected Clips";
                    monitorDirection.clear();
                }
                return true;
            }
        }
        if((event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress) &&
           (continuousGesture || (heldEditActive && heldEditActive())) && commands.page()=="edit" &&
           !QApplication::activeModalWidget() && !QApplication::activePopupWidget() && isExtendEditShortcut){
            auto *key=static_cast<QKeyEvent *>(event);
            if(!key->isAutoRepeat() && isExtendEditShortcut(QKeySequence(key->key()|int(key->modifiers()))))
                prepareExtendEdit();
        }
        if(event->type()==QEvent::Shortcut && receiver->objectName()=="editNudgeTrimStepExtendEdit")
            logEvent("trackpad.edit-chord.native-shortcut",{{"fingers",contactCount}});
        if(event->type()==QEvent::Show && receiver->objectName()=="widgetEditTimelinePlayer")QTimer::singleShot(0,this,[this]{if(!playbackGesture)playback.discover();});
        if(event->type()==QEvent::KeyPress && !ClipColorSelector::inputActive())playback.cancelResume();
        if(event->type()==QEvent::NativeGesture && !ClipColorSelector::inputActive() && pinchEnabled && !QApplication::activeModalWidget() &&
           !QApplication::activePopupWidget() && commands.page()=="edit") {
            const bool owned=hardware.suppressWheel(false)!=0;
            auto &gesture=*static_cast<QNativeGestureEvent *>(event);
            if(pinch.handle(qobject_cast<QWidget *>(receiver),QApplication::focusWidget(),
                gesture,owned)) {
                if(!owned && physics.moving())cancel();
                if(!owned && gesture.gestureType()==Qt::ZoomNativeGesture && gesture.value()!=0 && TrackpadMonitorFeed::observed()) {
                    const auto sample=hardware.monitorSample();
                    TrackpadMonitorFeed::Frame frame{sample.x,sample.y,2,0,"edit",gesture.value()>0?"Timeline Zoom In":"Timeline Zoom Out",sample.monitorPoints,sample.fingers==2?sample.monitorCount:0,gesture.value()>0?"pinch out":"pinch in"};
                    frame.magnification=gesture.value();TrackpadMonitorFeed::publish(frame);
                }
                return true;
            }
        }
        if(event->type()!=QEvent::Wheel || keyboardMode.deliveringWheel() || continuous.deliveringWheel() || QApplication::activeModalWidget())return false;
        const auto phase=static_cast<QWheelEvent *>(event)->phase();
        const auto fingers=hardware.suppressWheel(phase==Qt::ScrollMomentum || phase==Qt::ScrollUpdate || phase==Qt::ScrollEnd,phase==Qt::ScrollMomentum);
        if(!fingers)return false;
        if(fingers==2 || blockedUntilLift)return true;
        return commands.hasPage(fingers,commands.page());
    }
    bool pageSupported(const QString &page) const {
        return commands.hasPage(3,page) || commands.hasPage(4,page);
    }
    void refresh() {
        cancel();pinch.reset();blockedUntilLift=false;qApp->removeEventFilter(this);
        const auto preferencesValue=preferences->value();
        continuous.configureFollow(preferencesValue.clipMoveFollow);
        pinchEnabled=preferencesValue.pinchZoom;hapticEnabled=preferencesValue.hapticFrames;linearSensitivity=preferencesValue.motion.linearSensitivity;
        auto motion=preferencesValue.motion;
        if(!preferencesValue.flickEnabled)motion.flickHalfLife=0;
        motion.threeVertical=motion.three==TrackpadPhysics::Mode::Combined || preferencesValue.bindings.contains("three");
        motion.fourVertical=motion.four==TrackpadPhysics::Mode::Combined || preferencesValue.bindings.contains("four");
        assignmentsActive=!preferencesValue.bindings.isEmpty();
        motion.threeLockAxis=preferencesValue.bindings.contains("three");
        motion.fourLockAxis=preferencesValue.bindings.contains("four");physics.configure(motion);
        if(!preferences->value().enabled || qApp->applicationState()!=Qt::ApplicationActive ||
           QCoreApplication::closingDown()) {
            mouseDrag.deactivate();
            hardware.stop();return;
        }
        commands.configure(preferencesValue.bindings);
        playback.discover();
        hardware.configureWheel(motion.three!=TrackpadPhysics::Mode::Off,motion.four!=TrackpadPhysics::Mode::Off);
        const auto error=hardware.start();
        if(!error.isEmpty())report(error);
        else qApp->installEventFilter(this);
    }
    void receive(const TrackpadPhysics::Sample *frames,std::size_t count) {
        const auto page=commands.page();
        if(!preferences->value().enabled || qApp->applicationState()!=Qt::ApplicationActive ||
           (!pageSupported(page) && !ClipColorSelector::inputActive()) || QApplication::activeModalWidget() ||
           (mouseDrag.active() && QApplication::activePopupWidget())){
            if(count && TrackpadMonitorFeed::observed()) {
                const auto &sample=frames[count-1];TrackpadMonitorFeed::publish({sample.x,sample.y,sample.fingers,0,page,{},sample.monitorPoints,sample.monitorCount});
            }
            cancel();return;
        }
        if(contactCount && gesturePage!=page){cancel();blockedUntilLift=true;}
        for(std::size_t i=0;i<count;++i) {
            const auto &sample=frames[i];
            const auto evidence=contactEvidence.observe(sample,TrackpadHardware::now());
            if(!evidence.isEmpty())QTimer::singleShot(0,this,[evidence]{logEvent("trackpad.gesture.contacts",evidence);});
            if(blockedUntilLift) {if(!sample.fingers)blockedUntilLift=false;continue;}
            if (auto *selector = ClipColorSelector::active()) {
                contactCount = sample.fingers;
                gesturePage = page;
                const auto result = picker.sample(sample);
                if (result.action == ClipColorGesture::Action::Apply) selector->confirm();
                else if (result.action == ClipColorGesture::Action::Cancel) selector->cancel();
                else selector->gestureMotion(result.steps,!sample.fingers);
                continue;
            }
            if(sample.fingers && !contactCount) {
                nativeMoveKey=0;
                frameSteps.reset();
                speed.reset();
                bindingSource.clear();
                dragFailure.clear();
                gesturePage=page;monitorAction.clear();monitorDirection.clear();continuous.finish();continuousGesture=false;activeOperation=Operation::Invalid;pendingContinuous=0;pending=0;pendingCommand.clear();gestureRouted=false;heldGesture=false;lastRouteJog=false;commands.end();
            } else if(sample.fingers!=contactCount && !gestureRouted)pending=0;
            using Contact=TrackpadDragMotion::Contact;
            const auto contact=mouseDrag.active()?dragContact.sample(sample.fingers,sample.rawContacts,
                sample.identity,sample.time):Contact::Result::Continue;
            if(contact==Contact::Result::Pause)continue;
            if(contact==Contact::Result::Resume) {
                previousContact=sample;
                physics.stop();
                physics.sample(sample,mouseDrag.usesVerticalInput());
                continue;
            }
            const auto before=previousContact;previousContact=sample;
            const bool sameContacts=before.fingers==sample.fingers && before.identity==sample.identity && sample.fingers>=3;
            contactCount=sample.fingers;
            const auto delta=physics.sample(sample,mouseDrag.usesVerticalInput());
            if(delta && !gestureRouted && (contactCount==3 || contactCount==4) && commands.hasPage(contactCount,page)) {
                gestureRouted=true;routeLogged=false;
                commands.begin(contactCount,physics.combined(),preferences->value().verticalDragKey);
            }
            const bool navigationStep = delta && gestureRouted && !mouseDrag.active() &&
                route(delta, sample.time);
            if(contact==Contact::Result::Finish) {
                const auto error=mouseDrag.finish();
                if(!error.isEmpty())dragFailed(error);
                physics.stop();
                blockedUntilLift=sample.fingers!=0;
                if(blockedUntilLift) {
                    cancel();
                    continue;
                }
            }
            if(mouseDrag.active() && sameContacts) {
                const bool circular=physics.axis()==TrackpadPhysics::Axis::Circular;
                const auto factor=mouseDrag.horizontalClip()?speed.use(GestureSpeed::Action::Drag):1.;
                const auto motion=mouseDrag.sample(sample.x-before.x,sample.y-before.y,delta,circular,linearSensitivity,factor);
                if(TrackpadMonitorFeed::observed()) {
                    const auto movement=mouseDrag.vertical()?-motion.y():motion.x();
                    if(movement)monitorDirection=mouseDrag.vertical() ? (movement>0?"up":"down") : (movement>0?"right":"left");
                }
            }
            if(TrackpadMonitorFeed::observed()){
                if(sample.fingers)monitorCoasting=false;
                const bool ordinaryJog=monitorAction=="Timeline Jog";
                TrackpadMonitorFeed::Frame frame{sample.x,sample.y,sample.fingers,ordinaryJog || blockedUntilLift || !dragFailure.isEmpty()?0:delta,page,monitorAction,sample.monitorPoints,sample.monitorCount,monitorDirection};
                frame.speedAction=gestureSpeedAction();
                frame.navigationStep = navigationStep;
                frame.bindingSource=bindingSource;
                frame.failure=dragFailure;
                TrackpadMonitorFeed::publish(frame);
            }
            if(!contactCount && (playback.pausedForInput() || commands.usedCustom() || heldGesture || !lastRouteJog || keyboardMode.mode()!=TrackpadKeyboardMode::Mode::Jog))physics.stop();
        }
        if (ClipColorSelector::inputActive()) return;
        if(!contactCount && !pending)keyboardMode.finish();
        // An admitted sparse jog step or discrete command should leave on the
        // next GUI turn. Keep the 16 ms cadence for coasting and native
        // continuous edit batching, which can launch more expensive work.
        const bool batched=mouseDrag.active() || pendingContinuous || continuousGesture || physics.moving();
        if(batched || (playbackGesture && !contactCount && !pending)) {
            if(!timer.isActive())timer.start();
        } else if((pending || !pendingCommand.isEmpty()) && !timer.isActive() && !deliveryQueued) {
            deliveryQueued=true;
            QTimer::singleShot(0,this,[this]{
                deliveryQueued=false;
                if(pending || !pendingCommand.isEmpty())flush();
            });
        }
    }
    void flush() {
        const auto now=TrackpadHardware::now();
        if(commands.page()!=gesturePage || QApplication::activeModalWidget()){blockedUntilLift=contactCount!=0;cancel();return;}
        if(mouseDrag.active()){
            const auto error=mouseDrag.flush(qApp->applicationState()==Qt::ApplicationActive);
            if(!error.isEmpty())dragFailed(error);
            return;
        }
        const bool heldNow=heldEditActive && heldEditActive();
        if(pendingHeld!=heldNow){continuous.finish();pendingContinuous=0;continuousGesture=false;activeOperation=Operation::Invalid;pending=0;pendingCommand.clear();pendingHeld=heldNow;}
        // A quick lift can arrive before the first queued jog. Admit the
        // transport before sampling any inertia, including on that first turn.
        if (pending && !heldNow && !pendingHeld && !playbackGesture &&
            keyboardMode.mode()==TrackpadKeyboardMode::Mode::Jog) {
            playbackGesture=true;
            playback.begin();
            if (!contactCount && playback.pausedForInput()) physics.stop();
        }
        const auto coast=playback.pausedForInput() ? 0 : physics.tick(now);
        if(coast && gestureRouted && !commands.usedCustom())route(coast,now);
        if(pendingContinuous) {
            const auto delta=pendingContinuous;pendingContinuous=0;
            const auto error=continuous.move(delta,activeOperation,[this]{return commands.nativeEditUnchanged();},commands.clips());
            if(!error.isEmpty()){report(error);blockedUntilLift=contactCount!=0;cancel();return;}
            recordDelivery(TrackpadHardware::now(),monitorAction.isEmpty()?QString("Continuous edit"):monitorAction,delta);
        }
        else if(continuousGesture && contactCount && activeOperation==Operation::Move)continuous.followMove();
        if(continuousGesture && !contactCount){continuous.finish();continuousGesture=false;activeOperation=Operation::Invalid;}
        if(!pendingCommand.isEmpty()) {
            const auto id=pendingCommand;pendingCommand.clear();
            if (id=="clip-color.selector" && openClipColorSelector) {
                if (!ClipColorSelector::invokeGesture(openClipColorSelector)) report("Select clips to choose a color.");
                return;
            }
            const auto error=commands.execute(id);
            if(!error.isEmpty()){report(error);blockedUntilLift=contactCount!=0;cancel();return;}
            recordDelivery(TrackpadHardware::now(),id,1);
        }
        int deliveredJog=0;
        if(pending) {
            const auto delta=pending;pending=0;
            const bool held=heldEditMotion && heldEditMotion(delta);
            const bool ordinary=keyboardMode.mode()==TrackpadKeyboardMode::Mode::Jog;
            const auto error=held?QString():ordinary?MacTrackpadJogDelivery::send(delta,&frameSteps):keyboardMode.move(delta);
            if(!error.isEmpty()){report(error);blockedUntilLift=contactCount!=0;cancel();return;}
            lastFailure.clear();
            recordDelivery(TrackpadHardware::now(),held?QString("Held edit"):keyboardMode.label(),delta);
            if(!held && !pendingHeld && ordinary){deliveredJog=delta;if(hapticEnabled && contactCount && !physics.moving())haptics.pulse(delta,physics.frameRate(),now); }
        }
        if(TrackpadMonitorFeed::observed() && (deliveredJog || monitorCoasting || (!contactCount && physics.moving())))publishJog(deliveredJog);
        if(!contactCount)keyboardMode.finish();
        if(!physics.moving() && pendingCommand.isEmpty() && !pendingContinuous){
            timer.stop();
            if(playbackGesture && !contactCount){
                playbackGesture=false;
                playback.finish(!commands.usedCustom() && !heldGesture);
            }
        }
    }
    void recordDelivery(double time,const QString &action,int delta) {
        commands.motionDelivered();
        const auto evidence=contactEvidence.firstDelivery(time,action,delta);
        if(!evidence.isEmpty())QTimer::singleShot(0,this,[evidence]{logEvent(evidence.contains("direction_change")?"trackpad.gesture.direction-change":"trackpad.gesture.delivery",evidence);});
    }
    void publishJog(int delivered) {
        const auto sample=hardware.monitorSample();
        const bool coasting=contactCount==0 && physics.moving();
        TrackpadMonitorFeed::Frame frame{sample.x,sample.y,contactCount,delivered,gesturePage,"Timeline Jog",sample.monitorPoints,sample.fingers==contactCount?sample.monitorCount:0,monitorDirection};
        frame.speedAction=gestureSpeedAction();
        frame.coasting=coasting;monitorCoasting=coasting;TrackpadMonitorFeed::publish(frame);
    }
    bool route(int delta,double now) {
        const bool heldNow=heldEditActive && heldEditActive();
        if(pendingHeld!=heldNow){continuous.finish();pendingContinuous=0;continuousGesture=false;activeOperation=Operation::Invalid;pending=0;pendingCommand.clear();pendingHeld=heldNow;}
        const bool positive=(delta>0)!=preferences->value().motion.invert;
        QString gesture;
        switch(physics.axis()) {
            case TrackpadPhysics::Axis::Horizontal:gesture=positive?"right":"left";break;
            case TrackpadPhysics::Axis::Vertical:gesture=positive?"up":"down";break;
            case TrackpadPhysics::Axis::Circular:gesture=positive?"clockwise":"counterclockwise";break;
        }
        contactEvidence.routedAxis(physics.axis(),now);
        if(TrackpadMonitorFeed::observed())monitorDirection=gesture=="left"||gesture=="right"||gesture=="up"||gesture=="down"?gesture+" swipe":gesture+" rotation";
        const bool horizontal=physics.axis()!=TrackpadPhysics::Axis::Vertical;
        if(heldNow && horizontal) {
            lastRouteJog=false;
            if(TrackpadMonitorFeed::observed())monitorAction="Held edit";
            heldGesture=true;
            pendingCommand.clear();
            const auto action=heldEditSpeed?heldEditSpeed():GestureSpeed::Action::None;
            if(action!=GestureSpeed::Action::None)delta=speed.scale(action,delta);
            else speed.reset();
            accumulate(pending,delta);
            return false;
        }
        if(heldNow){speed.reset();return false;}
        if(!assignmentsActive && !commands.hasNativeEdit()) {
            lastRouteJog=keyboardMode.mode()==TrackpadKeyboardMode::Mode::Jog;
            if(TrackpadMonitorFeed::observed())monitorAction=keyboardMode.label();
            queueJog(delta,horizontal && lastRouteJog);
            return false;
        }
        const auto action=commands.resolve(gesture,now);
        if(!routeLogged)bindingSource=commands.source(gesture);
        lastRouteJog=action.kind==TrackpadCommandRouter::Route::Jog && gesturePage=="edit" && keyboardMode.mode()==TrackpadKeyboardMode::Mode::Jog;
        if(!routeLogged) {
            routeLogged=true;
            const QJsonObject decision{{"gesture",gesture},{"action",action.label},{"kind",int(action.kind)},{"selected_edit_points",commands.nativeEditPointCount()},{"delta",delta},{"context",commands.activeScope()},{"source",bindingSource},
                {"fingers",contactCount},{"first_route_ms",contactEvidence.admitted(now)},{"gui_handoff_ms",1000*std::max(0.,TrackpadHardware::now()-now)}};
            QTimer::singleShot(0,this,[decision]{logEvent("trackpad.gesture.route",decision);});
        }
        if(TrackpadMonitorFeed::observed() && (!action.label.isEmpty() || action.kind==TrackpadCommandRouter::Route::None))monitorAction=action.label.isEmpty()?QString("Unassigned"):action.label;
        const auto drag=gesturePage=="edit"?commands.drag(action,gesture,preferences->value().verticalDragKey,
                                                          preferences->value().motion.invert):std::nullopt;
        if(drag && (drag->nativeHorizontal || drag->returnToNative))nativeMoveKey=drag->key;
        if(drag && !drag->nativeHorizontal) {
            const auto error=mouseDrag.begin(drag->mode,drag->key,commands.clips(),drag->conversion,delta);
            logEvent("trackpad.clip-drag.begin",{{"action",action.label},{"started",error.isEmpty()},
                {"source",bindingSource},{"clips",commands.clips().size()},{"reason",error}});
            if(!error.isEmpty()){
                dragFailed(error);
                return false;
            }
            if(mouseDrag.horizontalClip())speed.use(GestureSpeed::Action::Drag);
            else speed.reset();
            recordDelivery(now,action.label,drag->conversion?delta*drag->conversion:delta);
            // Give the drag first refusal on its hold key before keyboard chords.
            if(drag->key)qApp->installEventFilter(this);
            dragContact.begin(previousContact.fingers,previousContact.identity);pending=0;pendingContinuous=0;pendingCommand.clear();lastRouteJog=false;
        } else if(action.kind==TrackpadCommandRouter::Route::Jog && gesturePage=="edit") {
            if(TrackpadMonitorFeed::observed())monitorAction=keyboardMode.label();
            if(continuousGesture)return false;
            if(pendingCommand.isEmpty())queueJog(delta,horizontal && lastRouteJog);
        } else if(gesturePage=="edit" && operationFor(action.kind)!=Operation::Invalid) {
            const auto operation=operationFor(action.kind);
            if(continuousGesture && operation!=activeOperation)return false;
            activeOperation=operation;pending=0;pendingCommand.clear();continuousGesture=true;
            const auto steps=positive?std::abs(delta):-std::abs(delta);
            if(horizontal && operation!=Operation::AudioLevel)
                accumulate(pendingContinuous,speed.scale(operation==Operation::Move?GestureSpeed::Action::Drag:GestureSpeed::Action::Jog,steps));
            else {
                speed.reset();
                accumulate(pendingContinuous,steps);
            }
        } else if(action.kind==TrackpadCommandRouter::Route::Command) {
            speed.reset();
            if(continuousGesture)return false;
            pending=0;pendingCommand=action.id;
            return TrackpadGestureBindings::navigationCommand(action.id);
        } else speed.reset();
        return false;
    }
    void queueJog(int delta,bool eligible) {
        if(eligible && (contactCount || speed.active()==GestureSpeed::Action::Jog))
            delta=speed.scale(GestureSpeed::Action::Jog,delta);
        else speed.reset();
        accumulate(pending,delta);
    }
    static void accumulate(int &queued,int delta){
        if((queued<0 && delta>0) || (queued>0 && delta<0))queued=0;
        queued=std::clamp(queued+delta,-120,120);
    }
    static Operation operationFor(TrackpadCommandRouter::Route::Kind kind) {
        using Route=TrackpadCommandRouter::Route;
        switch(kind){
            case Route::AudioLevel:return Operation::AudioLevel;
            case Route::MoveClips:return Operation::Move;
            case Route::Roll:return Operation::Roll;
            case Route::TrimIn:return Operation::TrimIn;
            case Route::TrimOut:return Operation::TrimOut;
            default:return Operation::Invalid;
        }
    }
    void dragFailed(const QString &error) {
        dragFailure=error;
        monitorDirection.clear();
        report(error);
        if(TrackpadMonitorFeed::observed()) {
            TrackpadMonitorFeed::Frame frame{0,0,contactCount,0,gesturePage,monitorAction};
            frame.failure=error;
            frame.bindingSource=bindingSource;
            TrackpadMonitorFeed::publish(frame);
        }
        blockedUntilLift=contactCount!=0;
        cancel();
    }
    void report(const QString &failure) {
        if(failure==lastFailure)return;
        lastFailure=failure;
        // Failure transitions only; never log individual contact frames.
        logEvent("trackpad.native-jog-unavailable",{{"reason",failure}});
    }
};
}
