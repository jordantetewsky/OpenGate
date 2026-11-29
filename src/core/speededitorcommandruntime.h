// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofiles.h"
#include "speededitorruntimeadmission.h"
#include "speededitorruntimecommands.h"
#include "speededitorgesturerouter.h"
#include "speededitorwheeldelivery.h"
#include "speededitorcommandqueue.h"
#include "speededitorholdrepeat.h"
#include "speededitorcontinuousruntime.h"
#include "speededitororiginaldelivery.h"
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
    struct Control {QString key;int logicalKey=0,selector=0;};
    struct Mapping {
        int logicalKey=0,selector=0;quint64 token=0;bool pairedEdges=false;
        SpeedEditorRuntimeBindings::Role role=SpeedEditorRuntimeBindings::Role::Actions;
        bool heldWheel=false,nativeEscWheel=false;
    };
    using Request=SpeedEditorGestureRouter::Input;
    struct Port {
        QList<Control> controls;
        SpeedEditorGestureSession::Factory gestures;
        SpeedEditorHoldRepeat::Clock repeatClock;
        std::function<QString()> acquire;
        std::function<void(const QList<Mapping> &)> publish;
        std::function<QList<Request>()> takeReady;
        std::function<bool()> release;
        std::function<QString()> inputFailure;
        std::function<QString()> inputStatus;
        std::function<bool(const Request &)> requestCurrent=[](const Request &){return true;};
        std::function<void()> invalidateInput;
        bool wholeReportRouting=false,nativeEscWheel=false;
        std::function<NativeCommandDescriptors::Snapshot(const QSet<QString> &)> capture;
        std::function<NativeCommandDispatch::Result(const Command &)> inspect,execute;
        std::function<bool(const Command &)> supports=NativeCommandDispatch::supports;
        std::function<SpeedEditorRuntimeCommands::Context()> contexts;
        std::function<QString()> blocked=PanelCommandContext::blocked;
        std::function<bool()> workspaceReady=[] {return true;};
        std::function<void()> readinessChanged;
        SpeedEditorContinuousRuntime::Port continuous;
        SpeedEditorOriginalCommands::Resolver originals;
        SpeedEditorOriginalDelivery::Port sourcePrepare;
    };
    explicit SpeedEditorCommandRuntime(std::shared_ptr<SpeedEditorProfiles> profiles,Port port,QObject *parent=nullptr)
        :QObject(parent),profiles(std::move(profiles)),port(std::move(port)),gestures(this->port.gestures),repeats(this->port.repeatClock),continuous(this->port.continuous),originalDelivery(this->port.sourcePrepare) {
        poll.setInterval(8);poll.setTimerType(Qt::PreciseTimer);
        connect(&poll,&QTimer::timeout,this,[this]{drain();});
        this->profiles->committedProfileChanged=[guard=QPointer<SpeedEditorCommandRuntime>(this)](const QJsonObject &) {
            if(guard)guard->refresh();
        };
        QTimer::singleShot(0,this,[this]{refresh();});
    }
    ~SpeedEditorCommandRuntime() override {profiles->committedProfileChanged={};stop();}
    bool needsRefresh() const {return retryable && !stopped;}
    QHash<QString,QString> commandLabels() const {return commands?commands->commandLabels():QHash<QString,QString>();}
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
        const auto inputStatus=port.inputStatus?port.inputStatus():QString();
        if(!inputStatus.isEmpty())return inputStatus;
        if(!active)return "Hardware remapping is not active. "+failure;
        bool keyActive=false;
        for(auto it=bindings.begin();it!=bindings.end();++it)if(it->key==key){keyActive=true;break;}
        if(!keyActive)return "Saved mapping is not active. "+failure;
        if(!gestures.failure().isEmpty())return "Gesture recognition is paused. "+gestures.failure();
        if(!deliveryFailure.isEmpty())return "Custom command delivery is paused. "+deliveryFailure;
        if(!originalDelivery.failure().isEmpty())return "Original native action: "+originalDelivery.failure();
        if(!continuous.failure().isEmpty())return "Native function: "+continuous.failure();
        if(entry && entry->role==SpeedEditorRuntimeBindings::Role::Modifier)return "Saved modifier assignment is ready.";
        if(entry && entry->role==SpeedEditorRuntimeBindings::Role::Mode)return "Saved dial-mode assignment is ready.";
        return entry && entry->pairedEdges?"Saved button gestures are active.":"Saved Single press command is active. The other gestures on this button are cleared.";
    }
    void refresh() {
        if(stopped)return;
        if(refreshing){refreshAgain=true;return;}
        refreshing=true;refreshAgain=false;
        const QPointer<SpeedEditorCommandRuntime> guard(this);
        apply();
        if(!guard)return;
        refreshing=false;
        if(refreshAgain)QTimer::singleShot(0,this,[this]{refresh();});
        else if(port.readinessChanged)port.readinessChanged();
    }
    void stop() {
        if(stopped)return;
        const QPointer<SpeedEditorCommandRuntime> guard(this);
        const auto adapter=port;
        stopped=true;active=false;poll.stop();
        if(port.publish)port.publish({});
        ++generation;bindings.clear();commands.reset();cancelGestures();
        if(!guard)return;
        const bool restored=!adapter.release || adapter.release();
        logEvent("speed-editor.runtime.stopped",{{"native_slots_restored",restored}});
    }
    void invalidateInputContext() {
        if(stopped)return;
        const QPointer<SpeedEditorCommandRuntime> guard(this);
        ++generation;contextInvalidated=true;
        if(port.invalidateInput)port.invalidateInput();
        if(guard)cancelGestures();
    }
    void drain() {
        if(!active && !continuous.pending()){poll.stop();return;}
        if(stopped || !port.takeReady || draining)return;
        draining=true;
        const auto adapter=port;
        const QPointer<SpeedEditorCommandRuntime> guard(this);
        struct DrainGuard {QPointer<SpeedEditorCommandRuntime> owner;~DrainGuard(){if(owner)owner->draining=false;}} drainGuard{guard};
        const auto currentGeneration=generation;
        const auto current=[&]{return guard && !stopped && generation==currentGeneration;};
        const auto ready=adapter.takeReady();if(!current())return;
        gestures.reconcile(adapter.requestCurrent);if(!current())return;
        originalDelivery.reconcile([&](const SpeedEditorOriginalDelivery::SourceRequest &source) {
            return (!adapter.requestCurrent || adapter.requestCurrent(source.input)) &&
                (!source.requiresHeld || (adapter.continuous.current && adapter.continuous.current(source.input)));
        });if(!current())return;
        if(ready.isEmpty() && !gestures.hasPending() && !delivery.hasPending() && !repeats.hasPending() && !continuous.pending())return;
        auto context=adapter.contexts?adapter.contexts():SpeedEditorRuntimeCommands::Context{};if(!current())return;
        if(contextInvalidated) {
            // The synchronous boundary already retired old raw input. This
            // batch belongs to the new epoch and may establish its context.
            contextInvalidated=false;lastContext=context;
        } else if(context!=lastContext) {
            // A native context change without a Qt boundary still must not
            // reinterpret the already-taken batch in the new destination.
            invalidateInputContext();if(!guard)return;
            lastContext=context;contextInvalidated=false;return;
        }
        const auto inputFailure=adapter.inputFailure?adapter.inputFailure():QString();if(!current())return;
        if(inputFailure!=lastInputFailure) {
            lastInputFailure=inputFailure;
            logEvent("speed-editor.runtime.input-status",{{"reason",inputFailure}});
        }
        const auto blockedInput=!inputFailure.isEmpty()?inputFailure:(adapter.blocked?adapter.blocked():QString());if(!current())return;
        if(!blockedInput.isEmpty()){invalidateInputContext();return;}
        continuous.reconcile(context);if(!current())return;
        gestures.suspend(false);
        if(!deliveryFailure.isEmpty())return;
        for(const auto &gesture:gestures.take())delivery.append(gesture);
        for(const auto &request:ready) {
            const bool admitted=!adapter.requestCurrent || adapter.requestCurrent(request);if(!current())return;
            const auto found=bindings.constFind(request.token);
            if(found==bindings.cend() || found->logicalKey!=request.logicalKey ||
               (commands->requiresContext(found->key) && !context.valid()) || !admitted)continue;
            repeats.edge(request);
            if(found->role==SpeedEditorRuntimeBindings::Role::Modifier) {
                repeats.cancelDevice(request.device);delivery.cancelRepeats(request.device);
            }
            if(request.wheel) {
                const auto planned=wheelDelivery.prepare(request,found->key,found->role==SpeedEditorRuntimeBindings::Role::Mode,
                    context,*commands,gestures.recognizedHold(request),[this](const QString &id){return continuous.supports(id);},gestures.heldGesture(request)=="double_hold");
                if(!planned.reason.isEmpty()){deliveryFailure=planned.reason;cancelGestures();return;}
                if(!planned.repetitions)continue;
                if(found->role==SpeedEditorRuntimeBindings::Role::Actions)gestures.useWheel(request);
                delivery.append({request,planned.gesture},planned.repetitions,planned.execute);
            } else if(found->role==SpeedEditorRuntimeBindings::Role::Actions)
                gestures.edge(request,commands->gesturePolicy(found->key,context,request.modifiers,&request.nativeSource));
            for(const auto &gesture:gestures.take())delivery.append(gesture);
            if(!current())return;
        }
        for(const auto &gesture:gestures.take())delivery.append(gesture);
        for(const auto &gesture:repeats.take())delivery.append(gesture);
        if(!delivery.failure().isEmpty()){deliveryFailure=delivery.failure();cancelGestures();return;}
        const auto batch=delivery.take();
        for(int deliveryIndex=0;deliveryIndex<batch.size();++deliveryIndex) {
            const auto &item=batch[deliveryIndex];
            const auto &gesture=item.gesture;
            const auto request=gesture.input;
            const bool admitted=!adapter.requestCurrent || adapter.requestCurrent(request);if(!current())return;
            const auto found=bindings.constFind(request.token);
            if(found==bindings.cend() || found->logicalKey!=request.logicalKey || !admitted) {repeats.cancel(request);continue;}
            if(gesture.repeated && !gestures.isHeld(request)){repeats.cancel(request);continue;}
            auto binding=found.value();
            // Earlier dispatches can change native focus without changing profile.
            const auto latest=adapter.contexts?adapter.contexts():SpeedEditorRuntimeCommands::Context{};if(!current())return;
            if(latest!=context) {
                invalidateInputContext();
                if(guard){lastContext=latest;contextInvalidated=false;}
                return;
            }
            binding.command=commands->resolve(binding.key,gesture.gesture,context,request.modifiers,&request.nativeSource);
            const auto blocked=!inputFailure.isEmpty()?inputFailure:(adapter.blocked?adapter.blocked():QString());if(!current())return;
            if(!blocked.isEmpty()) {
                invalidateInputContext();if(guard)reportDispatch(binding,request,"blocked",blocked);return;
            }
            const auto original=commands->original(binding.key,gesture.gesture,context,request.modifiers,&request.nativeSource);
            const bool continuousCommand=continuous.supports(binding.command.id);
            if(continuousCommand && !request.wheel &&
               ((gesture.gesture!="hold" && gesture.gesture!="double_hold") || gesture.repeated || !gestures.recognizedHold(request)))continue;
            if(item.execute && original.sourceProtocol && !originalDelivery.ready(request,context,binding.command)) {
                // Source preparation can stop transport. Finish any prior edit
                // before entering that native source protocol.
                if(continuous.pending()) {
                    const auto ended=continuous.cancel();if(!current())return;
                    if(ended.active) {
                        if(!delivery.defer(batch,deliveryIndex)){deliveryFailure=delivery.failure();cancelGestures();}
                        return;
                    }
                }
                const auto preparation=originalDelivery.prepare(request,context,binding.command,continuousCommand);if(!current())return;
                if(preparation.status!=SpeedEditorOriginalDelivery::Status::Unavailable) {
                    // Re-enter through the ordinary input/context/block gates
                    // even when a platform completes preparation synchronously.
                    if(!delivery.defer(batch,deliveryIndex)){deliveryFailure=delivery.failure();cancelGestures();}
                    return;
                }
                if(preparation.status==SpeedEditorOriginalDelivery::Status::Unavailable) {
                    reportDispatch(binding,request,"unavailable",preparation.reason);continue;
                }
            }
            if(continuousCommand) {
                if(request.wheel) {
                    const auto result=continuous.update(binding.command.id,request,context);if(!current())return;
                    reportDispatch(binding,request,result.ok?"invoked":"unavailable",result.reason);
                } else {
                    const auto result=continuous.begin(binding.command.id,request,context);if(!current())return;
                    reportDispatch(binding,request,result.ok?"invoked":"unavailable",result.reason);
                }
                continue;
            }
            if(request.wheel && continuous.pending()) {
                const auto ended=continuous.cancel();if(!current())return;
                if(ended.active)continue;
            }
            if(binding.command.id.isEmpty() || !item.execute)continue;
            if(gesture.gesture=="hold" && !gesture.repeated && gestures.isHeld(request))
                repeats.start(request,commands->holdRepeatRate(binding.key,context,request.modifiers));
            const auto execute=adapter.execute;
            const auto result=execute(binding.command);
            if(!current())return;
            reportDispatch(binding,request,NativeCommandDispatch::statusName(result.status),result.reason);
        }
    }

private:
    struct Binding {
        QString key,profileId;int logicalKey=0;Command command;
        SpeedEditorRuntimeBindings::Role role=SpeedEditorRuntimeBindings::Role::Actions;
    };
    std::shared_ptr<SpeedEditorProfiles> profiles;
    Port port;
    SpeedEditorGestureRouter gestures;
    SpeedEditorHoldRepeat repeats;
    SpeedEditorContinuousRuntime continuous;
    SpeedEditorOriginalDelivery originalDelivery;
    SpeedEditorWheelDelivery wheelDelivery;
    SpeedEditorCommandQueue delivery;
    QString deliveryFailure;
    QTimer poll;
    SpeedEditorRuntimeAdmission plan;
    QHash<quint64,Binding> bindings;
    std::shared_ptr<SpeedEditorRuntimeCommands> commands;
    SpeedEditorRuntimeCommands::Context lastContext;
    quint64 generation=0;
    quint64 nextToken=0;
    QString failure="Waiting for the native command catalog.",lastInputFailure;
    bool active=false,stopped=false,retryable=true,refreshing=false,refreshAgain=false,draining=false;
    bool contextInvalidated=false;
    void cancelGestures() {
        originalDelivery.cancel();
        gestures.suspend(true);gestures.suspend(false);
        delivery.clear();wheelDelivery.clear();repeats.clear();
        continuous.cancel();
    }
    void apply() {
        const QPointer<SpeedEditorCommandRuntime> guard(this);
        const auto adapter=port;
        ++generation;active=false;retryable=false;poll.stop();bindings.clear();commands.reset();gestures.clear();
        originalDelivery.cancel();
        delivery.clear();wheelDelivery.clear();repeats.clear();deliveryFailure.clear();
        continuous.cancel();
        if(!guard || stopped)return;
        if(continuous.pending())poll.start();
        if(adapter.publish)adapter.publish({});
        if(!guard || stopped)return;
        if(!profiles->error().isEmpty()){failure=profiles->error();return;}
        if(!adapter.acquire || !adapter.publish || !adapter.takeReady || !adapter.capture || !adapter.inspect || !adapter.execute) {
            failure="The physical input adapter is unavailable.";return;
        }
        const auto profile=profiles->committedProfile();
        QSet<QString> ids,verified;
        for(const auto &control:adapter.controls)verified.insert(control.key);
        ids=SpeedEditorRuntimeCommands::commandIds(profile);
        NativeCommandDescriptors::Snapshot catalog;
        if(ids.isEmpty())catalog.status=NativeCommandDescriptors::Status::Ready;
        else {
            const bool ready=!adapter.workspaceReady || adapter.workspaceReady();
            if(!guard)return;
            if(!ready) {catalog.reason="Open a project to activate saved mappings.";catalog.retryable=true;}
            else catalog=adapter.capture(ids);
        }
        if(!guard)return;
        // A native initializer can process application callbacks. Never activate a
        // snapshot superseded by a reentrant profile change during discovery.
        if(refreshAgain || profile!=profiles->committedProfile()){refreshAgain=true;return;}
        // A ready native tree can still be incomplete during project startup.
        // Missing requested identities get the same bounded readiness episode;
        // an invalid saved identity never becomes an unbounded polling loop.
        retryable=catalog.retryable || !catalog.missing.isEmpty();
        failure=catalog.reason;
        QHash<QString,SpeedEditorRuntimeBindings::CommandCapability> capabilities;
        for(auto it=catalog.commands.begin();it!=catalog.commands.end();++it) {
            SpeedEditorRuntimeBindings::CommandCapability result;result.nativeContext=it->context.id;
            const auto command=it.value();
            result.continuous=continuous.supports(command.id);
            if(adapter.supports && adapter.supports(command)) {
                if(!guard)return;
                if(!command.context.id.isEmpty()) {
                    result.supported=bool(adapter.contexts);result.reason=result.supported?QString():QStringLiteral("Native context is unavailable.");
                } else {
                    const auto inspected=adapter.inspect(command);if(!guard)return;
                    result.supported=inspected.status==NativeCommandDispatch::Status::Supported || inspected.status==NativeCommandDispatch::Status::Disabled;
                    result.reason=inspected.reason;
                    // A catalog entry can exist before its native menu action.
                    // Do not require opening the customization UI to retry it.
                    if(inspected.status==NativeCommandDispatch::Status::Unavailable)retryable=true;
                }
            } else result.reason="The platform does not support this native command identity.";
            if(!guard)return;
            capabilities.insert(it.key(),result);
            if(stopped || refreshAgain || profile!=profiles->committedProfile()){refreshAgain=!stopped;return;}
        }
        const auto eligibility=[capabilities](const QJsonObject &assignment) {
            auto result=capabilities.value(assignment.value("command").toString());
            if(!SpeedEditorProfile::fields(assignment,{"command","repeat_per_second"})) {
                result.supported=false;result.reason="Command parameters are not supported yet.";
            }
            return result;
        };
        plan=SpeedEditorRuntimeAdmission::prepare(profile,eligibility,verified,bool(adapter.gestures),bool(adapter.contexts),adapter.wholeReportRouting,adapter.nativeEscWheel,adapter.originals,bool(adapter.sourcePrepare));
        commands=std::make_shared<SpeedEditorRuntimeCommands>(profile,catalog,eligibility,adapter.originals);
        const auto initialContext=adapter.contexts?adapter.contexts():SpeedEditorRuntimeCommands::Context{};
        if(!guard)return;
        lastContext=initialContext;
        contextInvalidated=false;
        if(stopped || refreshAgain || profile!=profiles->committedProfile()){refreshAgain=!stopped;return;}
        QJsonArray rejected;
        for(const auto &entry:plan.controls())if(entry.status==SpeedEditorRuntimeAdmission::Status::Unsupported) {
            QJsonArray issues;for(const auto &issue:entry.issues)issues.append(issue.code);
            rejected.append(QJsonObject{{"key",entry.key},{"issues",issues}});
        }
        const auto eligible=plan.eligible();
        if(!plan.valid())failure=plan.error();
        else if(!eligible.isEmpty()) {
            const auto acquisition=adapter.acquire();
            if(!guard)return;
            failure=acquisition;
            if(stopped || refreshAgain || profile!=profiles->committedProfile()){refreshAgain=!stopped;return;}
            if(failure.isEmpty()) {
                QList<Mapping> mappings;
                for(const auto &entry:eligible)for(const auto &control:adapter.controls)if(control.key==entry.key) {
                    const auto token=++nextToken;
                    Binding binding;binding.key=entry.key;binding.profileId=profile.value("id").toString();binding.logicalKey=control.logicalKey;
                    binding.role=entry.role;
                    if(entry.role==SpeedEditorRuntimeBindings::Role::Actions && !gestures.configure(token,entry.pairedEdges,entry.doublePress)) {
                        failure="Native gesture detection is unavailable.";
                        rejected.append(QJsonObject{{"key",entry.key},{"issues",QJsonArray{"native-detector-unavailable"}}});break;
                    }
                    if(!guard)return;
                    if(stopped || refreshAgain || profile!=profiles->committedProfile()){refreshAgain=!stopped;return;}
                    bindings.insert(token,std::move(binding));
                    mappings.append({control.logicalKey,control.selector,token,entry.pairedEdges,entry.role,entry.heldWheel,entry.nativeEscWheel});break;
                }
                adapter.publish(mappings);
                if(!guard || stopped)return;
                if(refreshAgain || profile!=profiles->committedProfile()){refreshAgain=true;return;}
                active=!mappings.isEmpty();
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
