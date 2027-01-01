// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorruntimebindings.h"
#include "speededitorassignmentreferences.h"
#include "speededitordialcommands.h"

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
            Bindings::CommandCheck eligibility,const QSet<QString> &verifiedEligibleControlIds,
            const QSet<QString> &nativeTaps={},const QSet<QString> &pressOnly={}) {
        SpeedEditorRuntimeAdmission plan;
        Bindings bindings(committedProfile,eligibility);
        const auto references=speedEditorAssignmentReferences(committedProfile);
        plan.id=bindings.profileId();plan.problem=bindings.error();
        if(!plan.problem.isEmpty())return plan;
        const auto controls=committedProfile.value("controls").toObject();
        QSet<QString> chordKeys;
        const auto chords=SpeedEditorChords::bindings(committedProfile);
        for(auto it=chords.begin();it!=chords.end();++it) {
            const auto members=it.key().split('+');
            for(const auto &key:members)chordKeys.insert(key);
        }
        for(const auto &key:speedEditorControlIds()) {
            Entry entry;entry.key=key;
            const auto control=controls.value(key).toObject();
            if(nativeOnly(key,control) && !chordKeys.contains(key)) {plan.entries.append(entry);continue;}
            entry.status=Status::Unsupported;
            const auto reject=[&](QString code,QString text,QString gesture={}) {
                entry.issues.append({std::move(code),std::move(text),std::move(gesture)});
            };
            const bool modeKey=speedEditorNativeMode(key) || key=="dial";
            if(!verifiedEligibleControlIds.contains(key))reject("physical-control-unverified",
                "Physical remapping has not been verified for this button.");
            const auto role=bindings.role(key);
            if(modeKey && role!=Bindings::Role::Mode)reject("mode-only","This control selects a native dial mode.");
            if(pressOnly.contains(key) && role!=Bindings::Role::Actions)
                reject("single-press-only","This button provides only a single press.");
            if(role==Bindings::Role::Actions) {
                entry.press=bindings.resolve(key,"press");
                if(entry.press.kind==Bindings::Kind::Native && !nativeTaps.contains(key))
                    reject("native-press-unavailable","This button still needs a native single press. Assign a single press or explicitly clear it.","press");
            }
            if(role!=Bindings::Role::Modifier)for(const auto &ref:references) {
                if(ref.key!=key || (!ref.modifier.isEmpty() && bindings.role(ref.modifier)!=Bindings::Role::Modifier))continue;
                if(pressOnly.contains(key) && ref.gesture!="press")
                    reject("single-press-only","This button provides only a single press.",ref.gesture);
                if(!ref.modifier.isEmpty() && (!verifiedEligibleControlIds.contains(ref.modifier) || pressOnly.contains(ref.modifier)))
                    reject("physical-modifier-unverified","The modifier button is unavailable.",ref.gesture);
                const auto binding=bindings.resolve(key,ref.gesture,ref.context.isEmpty()?QStringList{}:QStringList{ref.context},
                                                    ref.modifier.isEmpty()?QStringList{}:QStringList{ref.modifier});
                if(SpeedEditorDialCommands::speedCommand(ref.command) && ref.gesture!="press" &&
                   ref.gesture!="double_press" && ref.gesture!="hold")
                    reject("speed-needs-button","Assign speed changes to a single press, double press or hold.",ref.gesture);
                else if(ref.command==SpeedEditorDialCommands::zoomBoth && ref.gesture!="hold")
                    reject("zoom-needs-hold","Assign Timeline Zoom to Hold.",ref.gesture);
                else if(SpeedEditorDialCommands::edit(ref.command) && ref.gesture!="hold")
                    reject("edit-needs-hold","Assign this edit to Hold.",ref.gesture);
                else if(SpeedEditorDialCommands::drag(ref.command) && ref.command!=SpeedEditorDialCommands::move &&
                        ref.gesture!="hold_left" && ref.gesture!="hold_right" && ref.gesture!="left" && ref.gesture!="right")
                    reject("drag-needs-direction","Assign this drag to a dial direction.",ref.gesture);
                else if(role==Bindings::Role::Mode && ref.modifier.isEmpty() && SpeedEditorDialCommands::drag(ref.command))
                    reject("drag-needs-release","Assign a drag to a held button or modifier.",ref.gesture);
                else if(!binding.commandContext.isEmpty())
                    reject("native-command-context-unsupported","This native command requires a separate panel dispatcher.",ref.gesture);
                else if(!binding.commandSupported)
                    reject("gesture-command-unavailable",SpeedEditorProfile::gestureLabel(ref.gesture)+" is unavailable: "+binding.reason,ref.gesture);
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
