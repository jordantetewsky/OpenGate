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
        Bindings::Binding press;
        QList<Issue> issues;
    };
    static SpeedEditorRuntimeAdmission prepare(const QJsonObject &committedProfile,
            Bindings::CommandCheck eligibility,const QSet<QString> &verifiedEligibleControlIds) {
        SpeedEditorRuntimeAdmission plan;
        Bindings bindings(committedProfile,std::move(eligibility));
        plan.id=bindings.profileId();plan.problem=bindings.error();
        if(!plan.problem.isEmpty())return plan;
        const auto controls=committedProfile.value("controls").toObject();
        for(const auto &key:speedEditorControlIds()) {
            Entry entry;entry.key=key;
            const auto control=controls.value(key).toObject();
            if(nativeOnly(key,control)) {plan.entries.append(entry);continue;}
            entry.status=Status::Unsupported;
            const auto reject=[&](QString code,QString text,QString gesture={}) {
                entry.issues.append({std::move(code),std::move(text),std::move(gesture)});
            };
            if(!verifiedEligibleControlIds.contains(key))reject("physical-control-unverified",
                "Physical remapping has not been verified for this button.");
            if(bindings.role(key)!=Bindings::Role::Actions)reject("button-role-unsupported",
                "This runtime supports button actions; modifier and dial mode roles are not active yet.");
            if(!control.value("contexts").toObject().isEmpty())reject("context-overrides-unsupported",
                "This button has page or panel assignments. Context-aware physical remapping is not active yet.");
            if(!control.value("modifiers").toObject().isEmpty())reject("modifier-overrides-unsupported",
                "This button has modifier assignments. Modified physical remapping is not active yet.");
            if(bindings.role(key)==Bindings::Role::Actions) {
                entry.press=bindings.resolve(key,"press");
                if(entry.press.kind!=Bindings::Kind::Command)reject("custom-single-press-required",
                    "Assign a custom command to Single press before activating this button.","press");
                else if(!entry.press.commandContext.isEmpty())reject("native-command-context-unsupported",
                    "This command requires a native page or panel context that is not supported yet.","press");
                else if(!entry.press.commandSupported)reject("single-press-command-unavailable",
                    "The Single press command is not eligible for native dispatch: "+entry.press.reason,"press");
                for(const auto &gesture:SpeedEditorProfile::gestures("actions")) {
                    if(gesture=="press")continue;
                    const auto binding=bindings.resolve(key,gesture);
                    if(binding.kind!=Bindings::Kind::Disabled && binding.kind!=Bindings::Kind::Unassigned)
                        reject("other-gesture-must-be-cleared",
                            SpeedEditorProfile::gestureLabel(gesture)+" must be explicitly cleared or disabled for this runtime.",gesture);
                }
            }
            if(entry.issues.isEmpty())entry.status=Status::Eligible;
            plan.entries.append(entry);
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
    static bool nativeOnly(const QString &key,const QJsonObject &control) {
        if(control.isEmpty())return true;
        if(control.value("behavior").toString()!=SpeedEditorProfile::defaultBehavior(key) ||
           !control.value("contexts").toObject().isEmpty() || !control.value("modifiers").toObject().isEmpty())return false;
        const auto gestures=control.value("gestures").toObject();
        for(auto it=gestures.begin();it!=gestures.end();++it)if(it.value().toObject().value("native")!=true)return false;
        return true;
    }
};
} // namespace Unbound
