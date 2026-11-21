// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorruntimebindings.h"

namespace Unbound {
// Compiles a saved profile into eligibility for the verified whole-button input
// boundary. No settings writes, input handling, native discovery or dispatch.
class SpeedEditorRuntimeAdmission {
public:
    using Bindings=SpeedEditorRuntimeBindings;
    enum class Status { Native, Eligible, Unsupported };
    struct Issue { QString code,text,gesture; };
    struct Entry {
        QString key;
        Status status=Status::Native;
        Bindings::Role role=Bindings::Role::Actions;
        Bindings::Binding press;
        QHash<QString,Bindings::Binding> gestures;
        bool pairedEdges=false,doublePress=false,heldWheel=false;
        QList<Issue> issues;
    };
    static SpeedEditorRuntimeAdmission prepare(const QJsonObject &committedProfile,
            Bindings::CommandCheck eligibility,const QSet<QString> &verifiedEligibleControlIds,bool nativeGestures=false,bool contextDispatch=false,
            bool wholeReportRouting=false) {
        SpeedEditorRuntimeAdmission plan;
        Bindings bindings(committedProfile,std::move(eligibility));
        plan.id=bindings.profileId();plan.problem=bindings.error();
        if(!plan.problem.isEmpty())return plan;
        const auto controls=committedProfile.value("controls").toObject();
        QStringList activeModifiers;
        QHash<QString,QSet<QString>> dependencies;
        if(wholeReportRouting)for(const auto &key:speedEditorControlIds())
            if(bindings.role(key)==Bindings::Role::Modifier)activeModifiers.append(key);
        for(const auto &key:speedEditorControlIds()) {
            Entry entry;entry.key=key;entry.role=bindings.role(key);
            const auto control=controls.value(key).toObject();
            if(nativeOnly(key,control,bindings)) {plan.entries.append(entry);continue;}
            entry.status=Status::Unsupported;
            const auto reject=[&](QString code,QString text,QString gesture={}) {
                for(const auto &issue:entry.issues)if(issue.code==code && issue.gesture==gesture)return;
                entry.issues.append({std::move(code),std::move(text),std::move(gesture)});
            };
            if(!verifiedEligibleControlIds.contains(key))reject("physical-control-unverified",
                "Physical remapping has not been verified for this button.");
            // A modifier's retained former actions are dormant, including their
            // contexts and other modifier layers. Only its physical key is owned.
            if(wholeReportRouting && entry.role==Bindings::Role::Modifier) {
                if(entry.issues.isEmpty())entry.status=Status::Eligible;
                plan.entries.append(entry);continue;
            }
            if(!wholeReportRouting && entry.role!=Bindings::Role::Actions)reject("button-role-unsupported",
                "This runtime supports button actions; modifier and dial mode roles are not active yet.");
            const auto contexts=control.value("contexts").toObject();
            if(!contexts.isEmpty() && !contextDispatch)reject("context-overrides-unsupported",
                "This button has page or panel assignments but the platform cannot verify native context.");
            QStringList scopes{QString()};for(auto it=contexts.begin();it!=contexts.end();++it)scopes.append(it.key());
            bool assigned=false;
            QStringList modifierCases{QString()};
            if(wholeReportRouting)for(const auto &modifier:activeModifiers)if(modifier!=key)modifierCases.append(modifier);
            const auto gestureNames=SpeedEditorProfile::gestures(entry.role==Bindings::Role::Mode?"mode":"actions");
            for(const auto &scope:scopes) {
                const auto local=scope.isEmpty()?control:contexts.value(scope).toObject();
                const auto modifiers=local.value("modifiers").toObject();
                for(auto it=modifiers.begin();it!=modifiers.end();++it)if(!wholeReportRouting && bindings.role(it.key())==Bindings::Role::Modifier)
                    reject("modifier-overrides-unsupported","Modified physical remapping is not active yet.");
                if(!wholeReportRouting && entry.role!=Bindings::Role::Actions)continue;
                for(const auto &modifier:modifierCases)for(const auto &gesture:gestureNames) {
                    const auto binding=bindings.resolve(key,gesture,scope.isEmpty()?QStringList():QStringList{scope},
                        modifier.isEmpty()?QStringList():QStringList{modifier});
                    if(!binding.modifier.isEmpty())dependencies[key].insert(binding.modifier);
                    if(scope.isEmpty() && modifier.isEmpty()) {entry.gestures.insert(gesture,binding);if(gesture=="press")entry.press=binding;}
                    const bool heldDirection=gesture=="hold_left" || gesture=="hold_right";
                    if(binding.kind==Bindings::Kind::Disabled || binding.kind==Bindings::Kind::Unassigned) {
                        if(wholeReportRouting && heldDirection)entry.heldWheel=true;
                        if(!wholeReportRouting && !nativeGestures && gesture=="press")reject("custom-single-press-required",
                            "Assign a custom command to Single press before activating this button.",gesture);
                        continue;
                    }
                    if(!wholeReportRouting && !nativeGestures && gesture!="press") {
                        reject("other-gesture-must-be-cleared",SpeedEditorProfile::gestureLabel(gesture)+
                            " must be explicitly cleared or disabled for this runtime.",gesture);continue;
                    }
                    if(binding.kind!=Bindings::Kind::Command) {
                        reject(nativeGestures || wholeReportRouting?"owned-gesture-native-unavailable":"custom-single-press-required",
                            nativeGestures || wholeReportRouting?SpeedEditorProfile::gestureLabel(gesture)+
                                " still uses Native. Combining Native and custom gestures on one button is not supported yet.":
                                "Assign a custom command to Single press before activating this button.",gesture);continue;
                    }
                    if(heldDirection && !wholeReportRouting) {
                        reject("held-wheel-routing-unavailable","Held wheel routing is not active yet.",gesture);continue;
                    }
                    if(!binding.commandSupported || (!binding.commandContext.isEmpty() && !contextDispatch)) {
                        const auto code=!binding.commandContext.isEmpty() && !contextDispatch?"native-command-context-unsupported":
                            nativeGestures || wholeReportRouting?"gesture-command-unavailable":"single-press-command-unavailable";
                        reject(code,"This gesture's native command is unavailable: "+binding.reason,gesture);continue;
                    }
                    assigned=true;
                    if(entry.role==Bindings::Role::Actions && gesture!="press")entry.pairedEdges=true;
                    if(gesture=="double_press")entry.doublePress=true;
                    if(heldDirection)entry.heldWheel=true;
                }
            }
            if(!assigned && !wholeReportRouting)reject("custom-command-required","Assign at least one custom command to activate this button.");
            if(entry.issues.isEmpty())entry.status=Status::Eligible;
            plan.entries.append(entry);
        }
        // A retained layer becomes active only when its modifier key can itself
        // be owned. Never admit a dependent and silently use its normal binding.
        for(auto &entry:plan.entries)for(const auto &modifier:dependencies.value(entry.key)) {
            const auto owner=plan.control(modifier);
            if(owner && owner->role==Bindings::Role::Modifier && owner->status==Status::Eligible)continue;
            entry.status=Status::Unsupported;
            entry.issues.append({"modifier-control-unavailable",
                "The modifier "+modifier+" cannot be activated by this physical input adapter.",{}});
        }
        return plan;
    }
    bool valid() const {return problem.isEmpty();}
    QString error() const {return problem;}
    QString profileId() const {return id;}
    // Eligible is an admission decision, not evidence that a hook is installed or
    // that a command is enabled. Activation and live dispatch recheck those gates.
    const QList<Entry> &controls() const {return entries;}
    const Entry *control(const QString &key) const {
        for(const auto &entry:entries)if(entry.key==key)return &entry;
        return nullptr;
    }
    QList<Entry> eligible() const {
        QList<Entry> result;
        for(const auto &entry:entries)if(entry.status==Status::Eligible)result.append(entry);
        return result;
    }
private:
    QString id,problem;
    QList<Entry> entries;
    static bool nativeOnly(const QString &key,const QJsonObject &control,const Bindings &bindings) {
        if(control.isEmpty())return true;
        if(control.value("behavior").toString()!=SpeedEditorProfile::defaultBehavior(key) ||
           !control.value("contexts").toObject().isEmpty())return false;
        const auto modifiers=control.value("modifiers").toObject();
        for(auto it=modifiers.begin();it!=modifiers.end();++it)if(bindings.role(it.key())==Bindings::Role::Modifier)return false;
        const auto gestures=control.value("gestures").toObject();
        for(auto it=gestures.begin();it!=gestures.end();++it)if(it.value().toObject().value("native")!=true)return false;
        return true;
    }
};
} // namespace Unbound
