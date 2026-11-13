// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofiles.h"
#include "speededitorruntimeadmission.h"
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
    struct Mapping {int logicalKey=0,selector=0;quint64 token=0;};
    struct Request {quint64 token=0;int logicalKey=0;quintptr device=0;quint64 epoch=0;};
    struct Port {
        QList<Control> controls;
        std::function<QString()> acquire;
        std::function<void(const QList<Mapping> &)> publish;
        std::function<QList<Request>()> takeReady;
        std::function<bool()> release;
        std::function<QString()> inputFailure;
        std::function<NativeCommandDescriptors::Snapshot(const QSet<QString> &)> capture;
        std::function<NativeCommandDispatch::Result(const Command &)> inspect,execute;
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
        return "Saved Single press command is active. The other gestures on this button are cleared.";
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
        for(const auto &request:ready) {
            const auto found=bindings.constFind(request.token);
            if(found==bindings.cend() || found->logicalKey!=request.logicalKey)continue;
            const auto binding=found.value();
            const auto blocked=!inputFailure.isEmpty()?inputFailure:(port.blocked?port.blocked():QString());
            if(!blocked.isEmpty()) {
                reportDispatch(binding,request,"blocked",blocked);continue;
            }
            const QPointer<SpeedEditorCommandRuntime> guard(this);
            const auto result=port.execute(binding.command);
            if(!guard)return;
            reportDispatch(binding,request,NativeCommandDispatch::statusName(result.status),result.reason);
            if(stopped)return;
        }
    }
private:
    struct Binding {QString key,profileId;int logicalKey=0;Command command;};
    std::shared_ptr<SpeedEditorProfiles> profiles;
    Port port;
    QTimer poll;
    SpeedEditorRuntimeAdmission plan;
    QHash<quint64,Binding> bindings;
    quint64 nextToken=0;
    QString failure="Waiting for the native command catalog.",lastInputFailure;
    bool active=false,stopped=false,retryable=true,refreshing=false,refreshAgain=false;
    void apply() {
        active=false;retryable=false;poll.stop();bindings.clear();
        if(port.publish)port.publish({});
        if(!profiles->error().isEmpty()){failure=profiles->error();return;}
        if(!port.acquire || !port.publish || !port.takeReady || !port.capture || !port.inspect || !port.execute) {
            failure="The physical input adapter is unavailable.";return;
        }
        const auto profile=profiles->committedProfile();
        QSet<QString> ids,verified;
        for(const auto &control:port.controls)verified.insert(control.key);
        const auto controls=profile.value("controls").toObject();
        for(auto it=controls.begin();it!=controls.end();++it) {
            const auto id=it.value().toObject().value("gestures").toObject().value("press").toObject().value("command").toString();
            if(!id.isEmpty())ids.insert(id);
        }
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
        plan=SpeedEditorRuntimeAdmission::prepare(profile,[&](const QJsonObject &assignment) {
            SpeedEditorRuntimeBindings::CommandCapability result;
            const auto command=catalog.commands.value(assignment.value("command").toString());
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
        },verified);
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
                    mappings.append({control.logicalKey,control.selector,token});break;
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
