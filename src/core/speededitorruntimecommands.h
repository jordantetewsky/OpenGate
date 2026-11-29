// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorruntimebindings.h"
#include "nativecommanddescriptors.h"
#include "speededitororiginalcommands.h"

namespace Unbound {
// Immutable command projection for one committed profile. Assignment inheritance
// belongs exclusively to SpeedEditorRuntimeBindings; no focus or input ownership.
class SpeedEditorRuntimeCommands {
public:
    struct Context {
        QStringList ids;
        QString fingerprint,reason;
        bool valid() const {
            if(!reason.isEmpty() || ids.size()>256)return false;
            QSet<QString> seen;
            for(const auto &id:ids) {
                if(id.isEmpty() || !SpeedEditorProfile::validContext(id) || seen.contains(id))return false;
                seen.insert(id);
            }
            return true;
        }
        bool operator==(const Context &other) const {return ids==other.ids && fingerprint==other.fingerprint && reason==other.reason;}
        bool operator!=(const Context &other) const {return !(*this==other);}
    };
    SpeedEditorRuntimeCommands(const QJsonObject &profile,NativeCommandDescriptors::Snapshot catalog,
            SpeedEditorRuntimeBindings::CommandCheck check,SpeedEditorOriginalCommands::Resolver originals={})
        :bindings(profile,std::move(check)),catalog(std::move(catalog)),originals(std::move(originals)) {
        for(const auto &key:speedEditorControlIds())for(const auto &binding:bindings.potentialBindings(key))
            if(!binding.assignmentContext.isEmpty() ||
               (binding.kind==SpeedEditorRuntimeBindings::Kind::Native && this->originals &&
                originalRequiresContext(key,binding.gesture)) ||
               (binding.kind==SpeedEditorRuntimeBindings::Kind::Command &&
                !this->catalog.commands.value(binding.commandId).context.id.isEmpty()))contextual.insert(key);
    }
    static QSet<QString> commandIds(const QJsonObject &profile) {
        QSet<QString> result;
        const SpeedEditorRuntimeBindings bindings(profile);
        for(const auto &key:speedEditorControlIds())for(const auto &binding:bindings.potentialBindings(key))
            if(binding.kind==SpeedEditorRuntimeBindings::Kind::Command)result.insert(binding.commandId);
        result.remove(QString());return result;
    }
    bool requiresContext(const QString &key) const {return contextual.contains(key);}
    QHash<QString,QString> commandLabels() const {return catalog.labels;}
    SpeedEditorGesturePolicy gesturePolicy(const QString &key,const Context &context,const QStringList &modifiers={},const SpeedEditorNativeSource *source=nullptr) const {
        if(requiresContext(key) && !context.valid())return {};
        const auto scopes=context.valid()?context.ids:QStringList();
        const auto twice=bindings.resolve(key,"double_press",scopes,modifiers);
        SpeedEditorGesturePolicy policy;bool nativeGate=false,nativePaired=false;
        // Only effective bindings participate. A Hold on another page cannot
        // change an Application single's timing in the current page.
        for(const auto &gesture:{"press","double_press","hold","hold_left","hold_right"}) {
            const auto binding=bindings.resolve(key,gesture,scopes,modifiers);
            if(binding.kind==SpeedEditorRuntimeBindings::Kind::Native && originals) {
                const auto native=originals(key,gesture,source);
                if(native.supported()) {
                    policy.paired=policy.paired || !native.policy || native.policy->paired;
                    if(native.policy && !nativeGate) {
                        policy.deferSingle=native.policy->deferSingle;policy.refreshWhenIdle=native.policy->refreshWhenIdle;
                        nativePaired=native.policy->paired;nativeGate=true;
                    }
                }
            } else if((binding.kind==SpeedEditorRuntimeBindings::Kind::Command && binding.commandSupported && QString(gesture)!="press") ||
                      (binding.kind==SpeedEditorRuntimeBindings::Kind::Disabled && (QString(gesture)=="double_press" || QString(gesture)=="hold")))
                policy.paired=true;
        }
        if(twice.kind==SpeedEditorRuntimeBindings::Kind::Native && originals) {
            const auto native=originals(key,"double_press",source);
            policy.nativeFamily=true;
            policy.flags=native.policy?native.policy->flags:(native.doublePress?3:1);
        } else if(twice.kind==SpeedEditorRuntimeBindings::Kind::Disabled ||
                  (twice.kind==SpeedEditorRuntimeBindings::Kind::Command && twice.commandSupported))policy.flags=3;
        // An assigned double must suppress the preceding original single.
        // Other edits retain a supplied Native gate: FULL VIEW gate0 intentionally
        // emits press and then Hold; each outcome keeps its own assignment.
        if(twice.kind==SpeedEditorRuntimeBindings::Kind::Disabled || twice.kind==SpeedEditorRuntimeBindings::Kind::Command) {
            policy.deferSingle=true;policy.refreshWhenIdle=false;
        }
        const auto hold=bindings.resolve(key,"hold",scopes,modifiers);
        if(!nativePaired && (hold.kind==SpeedEditorRuntimeBindings::Kind::Disabled || hold.kind==SpeedEditorRuntimeBindings::Kind::Command)) {
            // A direct raw-down family has no second timer outcome. Introducing
            // Hold must arbitrate its original single rather than execute both.
            policy.deferSingle=true;policy.refreshWhenIdle=false;
        }
        return policy;
    }
    bool doublePress(const QString &key,const Context &context,const QStringList &modifiers={},const SpeedEditorNativeSource *source=nullptr) const {
        return gesturePolicy(key,context,modifiers,source).flags!=1;
    }
    SpeedEditorOriginalCommands::Outcome original(const QString &key,const QString &gesture,const Context &context,
                                                  const QStringList &modifiers={},const SpeedEditorNativeSource *source=nullptr) const {
        if(!originals || (requiresContext(key) && !context.valid()))return {};
        const auto binding=bindings.resolve(key,assignmentGesture(gesture),context.valid()?context.ids:QStringList(),modifiers);
        if(gesture.startsWith("double_hold") && bindings.resolve(key,"double_press",context.valid()?context.ids:QStringList(),modifiers).kind!=SpeedEditorRuntimeBindings::Kind::Native)return {};
        return binding.kind==SpeedEditorRuntimeBindings::Kind::Native?originals(key,gesture,source):SpeedEditorOriginalCommands::Outcome{};
    }
    int holdRepeatRate(const QString &key,const Context &context,const QStringList &modifiers={}) const {
        if(requiresContext(key) && !context.valid())return 0;
        const auto binding=bindings.resolve(key,"hold",context.valid()?context.ids:QStringList(),modifiers);
        return binding.kind==SpeedEditorRuntimeBindings::Kind::Command && binding.commandSupported?
            binding.assignment.value("repeat_per_second").toInt():0;
    }
    NativeCommandIdentity::Command resolve(const QString &key,const QString &gesture,const Context &context,
                                           const QStringList &modifiers={},const SpeedEditorNativeSource *source=nullptr) const {
        if(requiresContext(key) && !context.valid())return {};
        const auto binding=bindings.resolve(key,assignmentGesture(gesture),context.valid()?context.ids:QStringList(),modifiers);
        if(binding.kind==SpeedEditorRuntimeBindings::Kind::Native && originals) {
            const auto original=this->original(key,gesture,context,modifiers,source);
            return original.kind==SpeedEditorOriginalCommands::Kind::Command?original.command:NativeCommandIdentity::Command{};
        }
        if(gesture=="double_hold" || binding.kind!=SpeedEditorRuntimeBindings::Kind::Command || !binding.commandSupported)return {};
        return catalog.commands.value(binding.commandId);
    }
private:
    bool originalRequiresContext(const QString &key,const QString &gesture) const {
        const auto outcome=originals(key,gesture,nullptr);
        if(outcome.kind==SpeedEditorOriginalCommands::Kind::Command)return true;
        if(gesture=="double_press" && outcome.policy && outcome.policy->flags==7)
            for(const auto &variant:{"double_hold","double_hold_left","double_hold_right"})
                if(originals(key,variant,nullptr).kind==SpeedEditorOriginalCommands::Kind::Command)return true;
        return false;
    }
    static QString assignmentGesture(const QString &gesture) {
        if(gesture=="double_hold")return "double_press";
        if(gesture=="double_hold_left")return "hold_left";
        if(gesture=="double_hold_right")return "hold_right";
        return gesture;
    }
    SpeedEditorRuntimeBindings bindings;
    NativeCommandDescriptors::Snapshot catalog;
    SpeedEditorOriginalCommands::Resolver originals;
    QSet<QString> contextual;
};
}
