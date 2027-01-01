// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofiles.h"
#include "speededitorruntimeadmission.h"
#include "speededitorgesturesession.h"
#include "speededitorgesturedevice.h"
#include "speededitordialcommands.h"
#include "speededitormonitorfeed.h"
#include "speededitormotiondelivery.h"
#include "gesturespeed.h"
#include <chrono>
#include "nativecommanddescriptors.h"
#include "nativecommanddispatch.h"
#include "panelcommandcontext.h"
#include "diagnostics.h"
#include <QTimer>
#include <memory>

namespace Unbound {
// Coordinates committed profiles, admission and deferred command execution.
// The platform port alone owns physical input and its native synchronization.
class SpeedEditorCommandRuntime : public QObject {
public:
    using Command=NativeCommandIdentity::Command;
    struct Control {QString key;int logicalKey=0,selector=0;bool supportsTap=true,pressOnly=false;};
    struct Mapping {
        int logicalKey=0,selector=0;
        quint64 token=0;
        bool left=false,right=false,mode=false,modifier=false;
        QList<int> dialPartners{};
        QList<int> chordPartners{};
    };
    struct Request {quint64 token=0;int logicalKey=0;quintptr device=0;quint64 epoch=0;int value=1;double time=0;int steps=0;int mode=0;};
    struct ColorWheel {
        std::function<bool(int)> advance;
        std::function<bool(bool)> finish;
    };
    struct Port {
        QList<Control> controls;
        std::function<QString()> acquire;
        std::function<void(const QList<Mapping> &)> publish;
        std::function<QList<Request>()> takeReady;
        std::function<bool()> release;
        std::function<QString()> inputFailure;
        std::function<NativeCommandDescriptors::Snapshot(const QSet<QString> &)> capture;
        std::function<NativeCommandDispatch::Result(const Command &)> inspect,execute;
        std::function<QStringList()> contexts;
        std::function<QString(const QString &,int,bool)> motion;
        std::function<bool()> jogging;
        std::function<void(const SpeedEditorPrecision::Rates &)> setRates;
        std::function<QString(const QString &)> nativeTap;
        std::function<ColorWheel(const QString &)> openColor;
        std::function<QString()> blocked=PanelCommandContext::blocked;
        std::function<bool()> workspaceReady=[] {return true;};
        std::function<double()> clock;
    };
    explicit SpeedEditorCommandRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,Port port,QObject *parent=nullptr)
        :QObject(parent),profiles(std::move(profiles)),port(std::move(port)),precision(this->profiles->precisionPath()) {
        precision.ratesChanged=this->port.setRates;
        precision.selectProfile(this->profiles->activeId());
        poll.setInterval(8);poll.setTimerType(Qt::PreciseTimer);
        SpeedEditorMonitorFeed::bind(this,[this]{return this->profiles->committedProfile();},
            [this](bool visible){monitorVisibility(visible);},[this](const QString &key) {
                const auto entry=plan.control(key);
                if(entry && entry->status==SpeedEditorRuntimeAdmission::Status::Native)return QString{};
                if(entry && entry->status==SpeedEditorRuntimeAdmission::Status::Eligible && active &&
                   (!this->port.inputFailure || this->port.inputFailure().isEmpty()))return QString{};
                return describe(key);
            },&precision);
        connect(&poll,&QTimer::timeout,this,[this]{drain();});
        this->profiles->committedProfileChanged=[guard=QPointer<SpeedEditorCommandRuntime>(this)](const QJsonObject &) {
            if(guard)guard->refresh();
        };
        // A profile save before the first event loop turn already published
        // the bindings. Replaying startup then would cancel a live hold.
        QTimer::singleShot(0,this,[this]{if(!active)refresh();});
    }
    ~SpeedEditorCommandRuntime() override {profiles->committedProfileChanged={};stop();}
    bool needsRefresh() const {return retryable && !stopped;}
    QString describe(const QString &key) const {
        if(!profiles->error().isEmpty())return profiles->error();
        const auto entry=plan.control(key);
        if(entry && entry->status==SpeedEditorRuntimeAdmission::Status::Native)return "Native Resolve behavior.";
        if(entry && entry->status==SpeedEditorRuntimeAdmission::Status::Unsupported) {
            QStringList issues;for(const auto &issue:entry->issues)issues.append(issue.text);
            return "Saved mapping is not active. "+issues.join(" ")+" Resolve's native behavior remains active.";
        }
        const auto inputFailure=port.inputFailure?port.inputFailure():QString();
        if(!inputFailure.isEmpty())return "Physical remapping is paused because native input could not be verified. Diagnostic details have been recorded.";
        if(!active)return "Hardware remapping is not active. "+failure;
        return "Saved gesture mappings are active.";
    }
    void refresh() {
        if(stopped)return;
        if(refreshing){refreshAgain=true;return;}
        refreshing=true;refreshAgain=false;
        apply();
        SpeedEditorMonitorFeed::changed();
        refreshing=false;
        if(refreshAgain)QTimer::singleShot(0,this,[this]{refresh();});
    }
    void stop() {
        if(stopped)return;
        stopped=true;active=false;poll.stop();
        if(port.publish)port.publish({});
        resetGestures();
        bindings.clear();
        const bool restored=!port.release || port.release();
        logEvent("speed-editor.runtime.stopped",{{"native_slots_restored",restored}});
    }
    SpeedEditorPrecision &wheelPrecision(){return precision;}
    void drain() {
        if((!active && !observingNative) || stopped || !port.takeReady)return;
        const auto ready=port.takeReady();
        const auto inputFailure=port.inputFailure?port.inputFailure():QString();
        if(inputFailure!=lastInputFailure) {
            lastInputFailure=inputFailure;
            logEvent("speed-editor.runtime.input-status",{{"reason",inputFailure}});
        }
        if(ready.isEmpty() && sessions.isEmpty())return;
        const auto blocked=!inputFailure.isEmpty()?inputFailure:(port.blocked?port.blocked():QString());
        if(!blocked.isEmpty()) {
            if(SpeedEditorMonitorFeed::observed()) {
                SpeedEditorMonitorFeed::Frame state;
                state.result=blocked;
                SpeedEditorMonitorFeed::publish(state);
            }
            resetGestures();
            return;
        }
        // The picker itself can take focus. Its captured selection owns the
        // release, even when the pointer crosses another panel mid-turn.
        const bool held=std::any_of(sessions.cbegin(),sessions.cend(),[](const auto &session){
            return !session.buttons().isEmpty();
        });
        const auto contexts=held || wheel.finish || ready.isEmpty()?lastContexts:
            port.contexts?port.contexts():QStringList{};
        if(contexts!=lastContexts)resetGestures();
        lastContexts=contexts;
        const auto currentGeneration=nextToken;
        for(int at=0;at<ready.size();++at) {
            auto request=ready.at(at);
            if(!request.token) {
                for(const auto &control:port.controls)
                    if(control.logicalKey==request.logicalKey) {
                        auto &keys=nativeHeld[request.device];
                        if(request.value==1 && !control.pressOnly && !keys.contains(control.key))keys.append(control.key);
                        if(!request.value)keys.removeAll(control.key);
                        if(keys.isEmpty())nativeHeld.remove(request.device);
                        if(request.value!=2)updatePrecision(request.device);
                        if(speedEditorNativeMode(control.key) && !request.steps)
                            sessions[request.device].setMode(control.key);
                        observe(control.key,request,{},"Native Resolve input");
                        break;
                    }
                continue;
            }
            const auto found=bindings.constFind(request.token);
            if(found==bindings.cend() || found->logicalKey!=request.logicalKey)continue;
            const auto binding=found.value();
            auto &session=sessions[request.device];
            if(request.value!=2 && resolver->role(binding.key)==SpeedEditorRuntimeBindings::Role::Modifier)
                logEvent("speed-editor.runtime.modifier",{{"key",binding.key},{"pressed",request.value==1}});
            if(!request.value && wheel.finish && wheelDevice==request.device && wheelKey==binding.key)
                logEvent("speed-editor.runtime.color-release",{{"key",binding.key}});
            if(request.value==2 && resolver->role(binding.key)==SpeedEditorRuntimeBindings::Role::Mode &&
               binding.key!="dial" && !speedEditorNativeMode(binding.key))
                session.setMode(binding.key);
            else if(request.mode && (request.value==2 || session.dialMode()=="dial" || speedEditorNativeMode(session.dialMode())))
                session.setMode(request.mode==1?"jog":request.mode==2?"shtl":"scrl");
            const auto time=request.time?request.time:now();
            auto actions=session.advance(*resolver,chords,contexts,time,binding.key,request.value,request.steps);
            if(request.value!=2)updatePrecision(request.device);
            if(actions.isEmpty() && SpeedEditorMonitorFeed::observed()) {
                observe(binding.key,request,{},request.value==0?"Released":request.value==1?"Pressed":"No assignment");
            }
            int reports=1;
            if(actions.size()==1 && actions.first().steps && !actions.first().finish) {
                reports=SpeedEditorMotionDelivery::combine(ready,at,actions.first().command,request);
                actions.first().steps=request.steps;
            }
            if(!deliver(actions,binding,request,currentGeneration,reports))return;
        }
        for(auto it=sessions.begin();it!=sessions.end();) {
            const auto actions=it.value().advance(*resolver,chords,contexts,now());
            if(!deliver(actions,{},Request{0,0,it.key()},currentGeneration))return;
            if(it.value().idle())it=sessions.erase(it);
            else ++it;
        }
    }
private:
    struct Binding {QString key,profileId;int logicalKey=0;Command command;};
    QHash<quintptr,SpeedEditorGestureDevice> sessions;
    QJsonObject chords;
    QHash<quintptr,QStringList> nativeHeld;
    void updatePrecision(quintptr device) {
        if(!resolver)return;
        const auto session=sessions.constFind(device);
        auto operation=session==sessions.cend()?QString{}:session->heldOperation(*resolver,lastContexts);
        if(operation.isEmpty())for(const auto &key:nativeHeld.value(device)) {
            const auto *native=SpeedEditorNativeCommands::forKey(key);
            if(native && SpeedEditorDialCommands::edit(native->id))operation=native->id;
        }
        precision.activate(SpeedEditorPrecision::operation(operation));
    }
    bool observingNative=false;
    void monitorVisibility(bool visible) {
        if(stopped || active)return;
        observingNative=false;
        if(!visible) {
            poll.stop();
            nativeHeld.clear();
            return;
        }
        if(!port.acquire || !port.takeReady)return;
        const auto error=port.acquire();
        if(!error.isEmpty()) {
            SpeedEditorMonitorFeed::Frame frame;
            frame.result=error;
            SpeedEditorMonitorFeed::publish(frame);
            return;
        }
        observingNative=true;
        poll.start();
    }
    QStringList lastContexts;
    std::unique_ptr<SpeedEditorRuntimeBindings> resolver;
    QHash<QString,Command> commands;
    double now() const {
        if(port.clock)return port.clock();
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void observe(const QString &key,const Request &request,const QString &command,const QString &result) {
        if(!SpeedEditorMonitorFeed::observed())return;
        SpeedEditorMonitorFeed::Frame frame;
        frame.key=key;
        frame.command=command;
        frame.result=result;
        frame.steps=request.steps;
        frame.gesture=request.steps<0?"Dial left":request.steps>0?"Dial right":
            request.value==0?"Release":request.value==1?"Press":speedEditorNativeMode(key)?"Mode":"Hold";
        frame.held=nativeHeld.value(request.device);
        frame.context=lastContexts.value(0,"Application");
        if(request.mode)frame.mode=request.mode==1?"jog":request.mode==2?"shtl":"scrl";
        const auto session=sessions.constFind(request.device);
        if(session!=sessions.cend()) {
            if(frame.mode.isEmpty() || !speedEditorNativeMode(session->dialMode()))frame.mode=session->dialMode();
            frame.held+=session->buttons();
        }
        SpeedEditorMonitorFeed::publish(frame);
    }
    void resetGestures() {
        sessions.clear();
        nativeHeld.clear();
        auto previous=std::exchange(wheel,{});
        if(previous.finish) {
            previous.finish(false);
            logEvent("speed-editor.runtime.color",{{"key",wheelKey},{"status","interrupted"}});
        }
        motionDirection.clear();
        precision.activate(SpeedEditorPrecision::Operation::Jog);
        wheelMotion.reset();
        if(port.motion)port.motion({},0,true);
    }
    bool deliver(const QList<SpeedEditorGestureSession::Action> &actions,Binding binding,const Request &request,
                 quint64 generation,int reports=1) {
        QPointer<SpeedEditorCommandRuntime> guard(this);
        for(const auto &action:actions) {
            if(!action.owner.isEmpty())binding.key=action.owner;
            if(SpeedEditorDialCommands::speedCommand(action.command)) {
                const auto target=precision.current();
                const auto mode=target==SpeedEditorPrecision::Operation::Vertical?SpeedEditorPrecision::label(target):
                    precision.cycle()?GestureSpeed::label(precision.mode(target)):QString("Speed could not be saved");
                logEvent("speed-editor.runtime.speed",{{"key",binding.key},{"command",action.command},
                    {"target",SpeedEditorPrecision::id(target)},{"mode",mode}});
                observe(binding.key,request,action.command,mode);
            } else if(action.wheel!=SpeedEditorGestureSession::Action::None && port.openColor) {
                const auto result=deliverColor(action,request.device);
                // Opening and turning can share a single request. Only the
                // turn carries physical motion into the device diagram.
                auto event=request;
                event.steps=action.steps;
                observe(binding.key,event,action.command,result);
            } else if(!action.nativeTap.isEmpty() || nativePress(action.command)) {
                const auto key=action.nativeTap.isEmpty()?nativePress(action.command)->key:action.nativeTap;
                const auto error=port.nativeTap?port.nativeTap(key):QString("Native tap unavailable.");
                if(!guard)return false;
                logEvent("speed-editor.runtime.native-tap",{{"key",key},{"reason",error},{"delivered",error.isEmpty()}});
                observe(binding.key.isEmpty()?key:binding.key,request,action.command,error.isEmpty()?"Native tap":error);
            } else if(action.finish || (port.motion && action.steps && isMotion(action.command))) {
                if(port.motion) {
                    const auto age=request.time?now()-request.time:-1.;
                    QElapsedTimer call;
                    call.start();
                    auto steps=action.steps;
                    if(action.finish)wheelMotion.reset();
                    else if(!action.command.startsWith("vertical-drag-") && !SpeedEditorDialCommands::zoom(action.command)) {
                        const auto operation=SpeedEditorPrecision::operation(action.command);
                        steps=wheelMotion.scale(operation,precision.mode(operation),steps);
                    }
                    const auto failure=port.motion(action.command,steps,action.finish);
                    if(!guard || nextToken!=generation)return false;
                    delivery.record(action.command,action.finish || !failure.isEmpty(),reports,age,call.nsecsElapsed());
                    if(!failure.isEmpty()) {
                        observe(binding.key,request,action.command,failure);
                        logEvent("speed-editor.runtime.motion",{{"reason",failure},{"command",action.command}});
                        resetGestures();
                        return false;
                    }
                    observe(binding.key,request,action.command,action.finish?"Finished":"Moving");
                    const int direction=action.finish?0:action.steps>0?1:-1;
                    if(motionDirection.value(request.device)!=direction || motionCommand!=action.command) {
                        motionCommand=action.command;
                        logEvent("speed-editor.runtime.motion",{{"key",binding.key},{"command",action.command},
                            {"direction",direction},{"finished",action.finish}});
                        if(direction)motionDirection.insert(request.device,direction);
                        else motionDirection.remove(request.device);
                    }
                }
            } else {
                if(!binding.key.isEmpty() && (!request.token || binding.logicalKey!=request.logicalKey)) {
                    for(auto it=bindings.cbegin();it!=bindings.cend();++it)if(it->key==binding.key) {
                        binding=*it;
                        break;
                    }
                }
                binding.command=commands.value(action.command);
                const auto result=port.execute(binding.command);
                if(!guard)return false;
                reportDispatch(binding,request,NativeCommandDispatch::statusName(result.status),result.reason);
                observe(binding.key,request,action.command,NativeCommandDispatch::statusName(result.status));
            }
            if(!guard || stopped || !active || nextToken!=generation)return false;
        }
        return true;
    }
    static bool isMotion(const QString &id) {
        return SpeedEditorDialCommands::contains(id);
    }
    static const SpeedEditorNativeCommands::Descriptor *nativePress(const QString &id) {
        if(!id.startsWith("speed-editor.native."))return nullptr;
        const auto *entry=SpeedEditorNativeCommands::find(id);
        return entry && entry->lifecycle==SpeedEditorNativeCommands::Lifecycle::PressRelease?entry:nullptr;
    }
    QString deliverColor(const SpeedEditorGestureSession::Action &action,quintptr device) {
        using Action=SpeedEditorGestureSession::Action;
        if(action.wheel==Action::Open) {
            if(wheel.finish)return "Another selector is active";
            wheel=port.openColor(action.command);
            wheelDevice=device;
            wheelKey=action.owner;
            if(!wheel.finish) {
                logEvent("speed-editor.runtime.color",{{"key",wheelKey},{"status","unavailable"},
                    {"command",action.command},{"context",lastContexts.value(0,"Application")}});
                return "Selector unavailable";
            }
        } else if(!wheel.finish || device!=wheelDevice || wheelKey!=action.owner)return "Selector inactive";
        if(action.wheel==Action::Turn) {
            if(wheel.advance && wheel.advance(action.steps))return "Preview";
            auto previous=std::exchange(wheel,{});
            previous.finish(false);
            return "Cancelled";
        }
        const bool closing=action.wheel==Action::Confirm;
        bool success=true;
        if(closing) {
            auto previous=std::exchange(wheel,{});
            success=previous.finish(true);
        }
        logEvent("speed-editor.runtime.color",{{"key",wheelKey},{"command",action.command},
            {"status",closing?(success?"committed":"cancelled"):"opened"}});
        return closing?(success?"Applied":"Cancelled"):"Opened";
    }
    std::shared_ptr<SpeedEditorProfiles> profiles;
    Port port;
    SpeedEditorPrecision precision;
    SpeedEditorPrecision::Motion wheelMotion;
    QTimer poll;
    SpeedEditorRuntimeAdmission plan;
    QHash<quint64,Binding> bindings;
    QHash<quintptr,int> motionDirection;
    SpeedEditorMotionDelivery delivery;
    QString motionCommand;
    ColorWheel wheel;
    quintptr wheelDevice=0;
    QString wheelKey;
    quint64 nextToken=0;
    QString failure="Waiting for the native command catalog.",lastInputFailure;
    bool active=false,stopped=false,retryable=true,refreshing=false,refreshAgain=false;
    void apply() {
        precision.selectProfile(profiles->activeId());
        active=false;observingNative=false;retryable=false;poll.stop();resetGestures();bindings.clear();chords={};
        if(port.publish)port.publish({});
        if(!profiles->error().isEmpty()){failure=profiles->error();return;}
        if(!port.acquire || !port.publish || !port.takeReady || !port.capture || !port.inspect || !port.execute) {
            failure="The physical input adapter is unavailable.";return;
        }
        const auto profile=profiles->committedProfile();
        QSet<QString> ids,verified,nativeTaps,pressOnly;
        for(const auto &control:port.controls) {
            verified.insert(control.key);
            if(control.supportsTap && port.nativeTap)nativeTaps.insert(control.key);
            if(control.pressOnly)pressOnly.insert(control.key);
        }
        const auto references=speedEditorAssignmentReferences(profile);
        for(const auto &reference:references)
            if(!SpeedEditorDialCommands::speedCommand(reference.command) && !isMotion(reference.command) &&
               !nativePress(reference.command) && !(reference.gesture=="hold" && port.openColor &&
               SpeedEditorGestureSession::colorWheel(reference.command)))ids.insert(reference.command);
        NativeCommandDescriptors::Snapshot catalog;
        if(ids.isEmpty())catalog.status=NativeCommandDescriptors::Status::Ready;
        else if(port.workspaceReady && !port.workspaceReady()) {
            catalog.reason="Open a project to activate saved mappings.";catalog.retryable=true;
        } else catalog=port.capture(ids);
        // A native initializer can process application callbacks. Never activate a
        // snapshot superseded by a reentrant profile change during discovery.
        if(refreshAgain || profile!=profiles->committedProfile()){refreshAgain=true;return;}
        retryable=catalog.retryable;
        failure=catalog.reason;
        for(auto &command:catalog.commands)command=NativeCommandDescriptors::editTimelineTarget(command);
        commands=catalog.commands;
        resolver=std::make_unique<SpeedEditorRuntimeBindings>(profile);
        plan=SpeedEditorRuntimeAdmission::prepare(profile,[&](const QJsonObject &assignment) {
            SpeedEditorRuntimeBindings::CommandCapability result;
            const auto id=assignment.value("command").toString();
            if(SpeedEditorDialCommands::speedCommand(id))return SpeedEditorRuntimeBindings::CommandCapability{true,{},{}};
            if(port.nativeTap && nativePress(id))return SpeedEditorRuntimeBindings::CommandCapability{true,{},{}};
            if(port.openColor && SpeedEditorGestureSession::colorWheel(id))
                return SpeedEditorRuntimeBindings::CommandCapability{true,{},{}};
            if(port.motion && isMotion(id))return SpeedEditorRuntimeBindings::CommandCapability{true,{},{}};
            const auto command=catalog.commands.value(id);
            result.nativeContext=command.context.id;
            if(assignment.size()!=1){result.reason="Command parameters are not supported yet.";return result;}
            if(!NativeCommandDispatch::supports(command)) {
                result.reason=command.id.isEmpty()?QString("The native command identity is unavailable."):QString("Page or panel commands are not supported yet.");
                return result;
            }
            const auto inspected=port.inspect(command);
            // Disabled native actions remain valid mappings: execute rechecks
            // enablement at each press and never falls back to the old action.
            result.supported=inspected.status==NativeCommandDispatch::Status::Supported ||
                inspected.status==NativeCommandDispatch::Status::Disabled;
            result.reason=inspected.reason;return result;
        },verified,nativeTaps,pressOnly);
        QJsonArray rejected;
        for(const auto &entry:plan.controls())if(entry.status==SpeedEditorRuntimeAdmission::Status::Unsupported) {
            QJsonArray issues;for(const auto &issue:entry.issues)issues.append(issue.code);
            rejected.append(QJsonObject{{"key",entry.key},{"issues",issues}});
        }
        const auto eligible=plan.eligible();
        const auto configured=SpeedEditorChords::bindings(profile);
        for(auto it=configured.begin();it!=configured.end();++it) {
            const auto command=SpeedEditorChords::command(it.value().toObject());
            const auto keys=it.key().split('+');
            const bool supported=SpeedEditorDialCommands::speedCommand(command) || nativePress(command) ||
                NativeCommandDispatch::supports(commands.value(command));
            if(supported && std::all_of(keys.begin(),keys.end(),[&](const QString &key){
                const auto *entry=plan.control(key);
                return entry && entry->status==SpeedEditorRuntimeAdmission::Status::Eligible;
            }))chords[it.key()]=it.value();
        }
        if(!plan.valid())failure=plan.error();
        else if(!eligible.isEmpty()) {
            failure=port.acquire();
            if(failure.isEmpty()) {
                QList<Mapping> mappings;
                for(const auto &entry:eligible)for(const auto &control:port.controls)if(control.key==entry.key) {
                    const auto token=++nextToken;
                    bindings.insert(token,{entry.key,profile.value("id").toString(),control.logicalKey,catalog.commands.value(entry.press.commandId)});
                    bool left=false,right=false;
                    for(const auto &ref:references) {
                        if(!ref.modifier.isEmpty() && resolver->role(ref.modifier)!=SpeedEditorRuntimeBindings::Role::Modifier)continue;
                        if(ref.key==entry.key && ref.gesture=="hold" &&
                           (isMotion(ref.command) || SpeedEditorGestureSession::colorWheel(ref.command)))left=right=true;
                        if(ref.key!=entry.key && !(ref.modifier==entry.key && (ref.key=="dial" || speedEditorNativeMode(ref.key))))continue;
                        left|=ref.gesture=="hold_left" || ref.gesture=="left";
                        right|=ref.gesture=="hold_right" || ref.gesture=="right";
                    }
                    if(!control.selector && !left && !right) {
                        bindings.remove(token);
                        break;
                    }
                    const bool mode=control.selector && resolver->role(entry.key)==SpeedEditorRuntimeBindings::Role::Mode;
                    const bool modifier=resolver->role(entry.key)==SpeedEditorRuntimeBindings::Role::Modifier;
                    Mapping mapping{control.logicalKey,control.selector,token,left,right,mode,modifier};
                    if(modifier)for(const auto &ref:references) {
                        if(ref.modifier!=entry.key || resolver->role(ref.key)!=SpeedEditorRuntimeBindings::Role::Actions)continue;
                        for(const auto &partner:port.controls)if(partner.key==ref.key && !mapping.dialPartners.contains(partner.logicalKey))
                            mapping.dialPartners.append(partner.logicalKey);
                    }
                    for(auto it=chords.begin();it!=chords.end();++it) {
                        const auto keys=it.key().split('+');
                        if(!keys.contains(entry.key))continue;
                        for(const auto &partner:port.controls)
                            if(partner.key!=entry.key && keys.contains(partner.key) && !mapping.chordPartners.contains(partner.logicalKey))
                                mapping.chordPartners.append(partner.logicalKey);
                    }
                    mappings.append(mapping);
                    break;
                }
                port.publish(mappings);active=!mappings.isEmpty();
                if(active)poll.start();
            }
        }
        if(!active && SpeedEditorMonitorFeed::observed())monitorVisibility(true);
        logEvent("speed-editor.runtime.profile",{{"profile",profile.value("id")},{"active",active},
            {"mapped_buttons",bindings.size()},{"unsupported",rejected},{"reason",failure}});
    }
    void reportDispatch(const Binding &binding,const Request &request,const QString &status,const QString &reason) {
        logEvent("speed-editor.runtime.command",{{"key",binding.key},{"command",binding.command.id},
            {"profile",binding.profileId},{"token",QString::number(request.token)},
            {"epoch",QString::number(request.epoch)},{"status",status},{"reason",reason},
            {"native_input_consumed",true}});
    }
};
}
