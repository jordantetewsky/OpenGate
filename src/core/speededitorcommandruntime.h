// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofiles.h"
#include "speededitorruntimeadmission.h"
#include "speededitorgesturesession.h"
#include "speededitordialcommands.h"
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
    struct Mapping {int logicalKey=0,selector=0;quint64 token=0;bool left=false,right=false;};
    struct Request {quint64 token=0;int logicalKey=0;quintptr device=0;quint64 epoch=0;int value=1;double time=0;int steps=0;};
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
        std::function<QString(const QString &)> nativeTap;
        std::function<std::function<void(bool)>()> openMarker;
        std::function<QString()> blocked=PanelCommandContext::blocked;
        std::function<bool()> workspaceReady=[] {return true;};
    };
    explicit SpeedEditorCommandRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,Port port,QObject *parent=nullptr)
        :QObject(parent),profiles(std::move(profiles)),port(std::move(port)) {
        poll.setInterval(8);poll.setTimerType(Qt::PreciseTimer);
        connect(&poll,&QTimer::timeout,this,[this]{drain();});
        this->profiles->committedProfileChanged=[guard=QPointer<SpeedEditorCommandRuntime>(this)](const QJsonObject &) {
            if(guard)guard->refresh();
        };
        QTimer::singleShot(0,this,[this]{refresh();});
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
    void drain() {
        if(!active || stopped || !port.takeReady)return;
        const auto ready=port.takeReady();
        const auto inputFailure=port.inputFailure?port.inputFailure():QString();
        if(inputFailure!=lastInputFailure) {
            lastInputFailure=inputFailure;
            logEvent("speed-editor.runtime.input-status",{{"reason",inputFailure}});
        }
        if(ready.isEmpty() && sessions.isEmpty())return;
        const auto blocked=!inputFailure.isEmpty()?inputFailure:(port.blocked?port.blocked():QString());
        if(!blocked.isEmpty()) {
            resetGestures();
            return;
        }
        const auto contexts=port.contexts?port.contexts():QStringList{};
        if(contexts!=lastContexts)resetGestures();
        lastContexts=contexts;
        const auto currentGeneration=nextToken;
        for(const auto &request:ready) {
            const auto found=bindings.constFind(request.token);
            if(found==bindings.cend() || found->logicalKey!=request.logicalKey)continue;
            const auto binding=found.value();
            auto &session=sessions[request.device];
            const auto time=request.time?request.time:now();
            auto actions=session.tick(time);
            if(request.value==1)actions+=session.press(*resolver,binding.key,contexts,time);
            else if(request.value==0)actions+=session.release(binding.key,time);
            else actions+=session.jog(*resolver,request.steps,contexts);
            if(!deliver(actions,binding,request,currentGeneration))return;
        }
        for(auto it=sessions.begin();it!=sessions.end();) {
            const auto actions=it.value().tick(now());
            if(!deliver(actions,{},Request{0,0,it.key()},currentGeneration))return;
            if(it.value().idle())it=sessions.erase(it);
            else ++it;
        }
    }
private:
    struct Binding {QString key,profileId;int logicalKey=0;Command command;};
    QHash<quintptr,SpeedEditorGestureSession> sessions;
    QStringList lastContexts;
    std::unique_ptr<SpeedEditorRuntimeBindings> resolver;
    QHash<QString,Command> commands;
    static double now() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void resetGestures() {
        sessions.clear();
        if(markerCompletion) {
            auto complete=std::exchange(markerCompletion,{});
            complete(false);
        }
        motionDirection.clear();
        if(port.motion)port.motion({},0,true);
    }
    bool deliver(const QList<SpeedEditorGestureSession::Action> &actions,Binding binding,const Request &request,quint64 generation) {
        QPointer<SpeedEditorCommandRuntime> guard(this);
        for(const auto &action:actions) {
            if(action.wheel!=SpeedEditorGestureSession::Action::None && port.openMarker) {
                if(action.wheel==SpeedEditorGestureSession::Action::Open && !markerCompletion) {
                    markerCompletion=port.openMarker();
                    markerDevice=request.device;
                    markerKey=action.owner;
                } else if(action.wheel==SpeedEditorGestureSession::Action::Confirm &&
                          markerCompletion && request.device==markerDevice && action.owner==markerKey) {
                    auto complete=std::exchange(markerCompletion,{});
                    complete(true);
                }
            } else if(!action.nativeTap.isEmpty()) {
                const auto error=port.nativeTap?port.nativeTap(action.nativeTap):QString("Native tap unavailable.");
                if(!guard)return false;
                logEvent("speed-editor.runtime.native-tap",{{"key",action.nativeTap},{"reason",error},{"delivered",error.isEmpty()}});
            } else if(action.finish || (port.motion && action.steps && isMotion(action.command))) {
                if(port.motion) {
                    const auto failure=port.motion(action.command,action.steps,action.finish);
                    if(!guard || nextToken!=generation)return false;
                    if(!failure.isEmpty()) {
                        logEvent("speed-editor.runtime.motion",{{"reason",failure},{"command",action.command}});
                        resetGestures();
                        return false;
                    }
                    const int direction=action.finish?0:action.steps>0?1:-1;
                    if(motionDirection.value(request.device)!=direction) {
                        logEvent("speed-editor.runtime.motion",{{"key",binding.key},{"command",action.command},
                            {"direction",direction},{"finished",action.finish}});
                        if(direction)motionDirection.insert(request.device,direction);
                        else motionDirection.remove(request.device);
                    }
                }
            } else {
                binding.command=commands.value(action.command);
                const auto result=port.execute(binding.command);
                if(!guard)return false;
                reportDispatch(binding,request,NativeCommandDispatch::statusName(result.status),result.reason);
            }
            if(!guard || stopped || !active || nextToken!=generation)return false;
        }
        return true;
    }
    static bool isMotion(const QString &id) {
        return SpeedEditorDialCommands::contains(id) || id=="speed-editor.native.move";
    }
    std::shared_ptr<SpeedEditorProfiles> profiles;
    Port port;
    QTimer poll;
    SpeedEditorRuntimeAdmission plan;
    QHash<quint64,Binding> bindings;
    QHash<quintptr,int> motionDirection;
    std::function<void(bool)> markerCompletion;
    quintptr markerDevice=0;
    QString markerKey;
    quint64 nextToken=0;
    QString failure="Waiting for the native command catalog.",lastInputFailure;
    bool active=false,stopped=false,retryable=true,refreshing=false,refreshAgain=false;
    void apply() {
        active=false;retryable=false;poll.stop();resetGestures();bindings.clear();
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
            if(!isMotion(reference.command))ids.insert(reference.command);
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
        commands=catalog.commands;
        resolver=std::make_unique<SpeedEditorRuntimeBindings>(profile);
        plan=SpeedEditorRuntimeAdmission::prepare(profile,[&](const QJsonObject &assignment) {
            SpeedEditorRuntimeBindings::CommandCapability result;
            const auto id=assignment.value("command").toString();
            if(port.openMarker && MarkerColorCommands::isSelector(id))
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
                        if(ref.key==entry.key && ref.gesture=="hold" && isMotion(ref.command))left=right=true;
                        if(ref.key!=entry.key && !(ref.modifier==entry.key && ref.key=="dial"))continue;
                        left|=ref.gesture=="hold_left" || ref.gesture=="left";
                        right|=ref.gesture=="hold_right" || ref.gesture=="right";
                    }
                    mappings.append({control.logicalKey,control.selector,token,left,right});break;
                }
                port.publish(mappings);active=!mappings.isEmpty();
                if(active)poll.start();
            }
        }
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
