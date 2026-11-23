// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include <QSet>
#include <functional>

namespace Unbound {
// Read-only projection of one committed profile. Resolves assignment inheritance;
// never detects focus/gestures, persists settings, owns hardware or dispatches.
class SpeedEditorRuntimeBindings {
public:
    enum class Role { Actions, Mode, Modifier };
    enum class Kind { Native, Disabled, Unassigned, Command, RoleOnly, Invalid };
    struct CommandCapability {
        bool supported=false;
        QString nativeContext;
        QString reason;
        bool continuous=false;
    };
    // The caller supplies copied descriptor eligibility, including parameter
    // support. This must not inspect GUI objects from an input callback thread.
    // Live command enablement is rechecked separately at dispatch time.
    using CommandCheck=std::function<CommandCapability(const QJsonObject &)>;
    struct Binding {
        Kind kind=Kind::Invalid;
        Role role=Role::Actions;
        QString key,gesture,profileId,assignmentContext,modifier,commandId,commandContext,reason;
        QJsonObject assignment;
        bool explicitAssignment=false,commandSupported=false,continuous=false;
    };

    // Publish saved(activeId()), never the profile owner's recoverable draft.
    explicit SpeedEditorRuntimeBindings(QJsonObject committedProfile,CommandCheck check={})
        : capability(std::move(check)),profile(std::move(committedProfile)) {
        if(profile==SpeedEditorProfile::native())return;
        problem=SpeedEditorProfile::validate(profile);
    }
    bool valid() const {return problem.isEmpty();}
    QString error() const {return problem;}
    QString profileId() const {return profile.value("id").toString();}
    Role role(const QString &key) const {
        const auto behavior=profile.value("controls").toObject().value(key).toObject().value("behavior")
            .toString(SpeedEditorProfile::defaultBehavior(key));
        return behavior=="modifier"?Role::Modifier:behavior=="mode"?Role::Mode:Role::Actions;
    }

    // The platform supplies verified, active native IDs in descending priority.
    // Application is implicit last. No page/panel hierarchy is guessed from IDs.
    // Modifier combinations have no schema representation and are rejected rather
    // than choosing whichever held modifier happens to be enumerated first.
    Binding resolve(const QString &key,const QString &gesture,const QStringList &contexts={},
                    const QStringList &heldModifiers={}) const {
        Binding result;result.key=key;result.gesture=gesture;result.profileId=profileId();result.role=role(key);
        if(!valid()){result.reason=problem;return result;}
        const auto ids=speedEditorControlIds();
        if(!ids.contains(key)){result.reason="unknown-control";return result;}
        if(contexts.size()>256){result.reason="invalid-context-chain";return result;}
        QSet<QString> seen;
        for(const auto &context:contexts) {
            if(context.isEmpty() || !SpeedEditorProfile::validContext(context) || seen.contains(context)) {
                result.reason="invalid-context-chain";return result;
            }
            seen.insert(context);
        }
        if(result.role==Role::Modifier) {
            result.kind=Kind::RoleOnly;result.reason="modifier-has-no-command-gesture";return result;
        }
        const QString behavior=result.role==Role::Mode?"mode":"actions";
        if(!SpeedEditorProfile::gestures(behavior).contains(gesture)) {
            result.reason="gesture-does-not-belong-to-control-role";return result;
        }
        QString modifier;
        for(const auto &held:heldModifiers) {
            if(held==key || held=="dial" || !ids.contains(held)) {
                result.reason="invalid-held-modifier";return result;
            }
            // Retained mappings of a button no longer configured as a modifier
            // stay inactive, exactly as the profile editor promises.
            if(role(held)!=Role::Modifier)continue;
            if(!modifier.isEmpty() && modifier!=held) {
                result.reason="multiple-modifiers-have-no-defined-binding";return result;
            }
            modifier=held;
        }
        const auto control=profile.value("controls").toObject().value(key).toObject();
        auto scopes=contexts;scopes.append(QString());
        // A modifier's Application mapping remains more specific than an ordinary
        // panel mapping. Missing modified gesture then inherits the normal layer.
        if(!modifier.isEmpty())for(const auto &scope:scopes) {
            const auto local=scope.isEmpty()?control:control.value("contexts").toObject().value(scope).toObject();
            const auto values=local.value("modifiers").toObject().value(modifier).toObject();
            if(values.contains(gesture))return finish(result,values.value(gesture).toObject(),scope,modifier);
        }
        for(const auto &scope:scopes) {
            const auto local=scope.isEmpty()?control:control.value("contexts").toObject().value(scope).toObject();
            const auto values=local.value("gestures").toObject();
            if(values.contains(gesture))return finish(result,values.value(gesture).toObject(),scope,{});
        }
        result.kind=Kind::Native;return result;
    }
    // Enumerate effective outcomes that this control can reach, using the same
    // inheritance rules as dispatch. Retained former roles and removed modifier
    // layers remain stored in the profile but cannot affect runtime discovery.
    QList<Binding> potentialBindings(const QString &key) const {
        QList<Binding> result;
        if(!valid() || !speedEditorControlIds().contains(key) || role(key)==Role::Modifier)return result;
        const auto control=profile.value("controls").toObject().value(key).toObject();
        QStringList scopes{QString()},modifiers{QString()};
        scopes.append(control.value("contexts").toObject().keys());
        for(const auto &candidate:speedEditorControlIds())
            if(candidate!=key && role(candidate)==Role::Modifier)modifiers.append(candidate);
        const auto gestures=SpeedEditorProfile::gestures(role(key)==Role::Mode?"mode":"actions");
        for(const auto &scope:scopes)for(const auto &modifier:modifiers)for(const auto &gesture:gestures)
            result.append(resolve(key,gesture,scope.isEmpty()?QStringList():QStringList{scope},
                modifier.isEmpty()?QStringList():QStringList{modifier}));
        return result;
    }
private:
    CommandCheck capability;
    QJsonObject profile;
    QString problem;
    Binding finish(Binding result,const QJsonObject &assignment,const QString &scope,const QString &modifier) const {
        result.assignment=assignment;result.assignmentContext=scope;result.modifier=modifier;result.explicitAssignment=true;
        if(assignment.value("native")==true)result.kind=Kind::Native;
        else if(assignment.value("disabled")==true)result.kind=Kind::Disabled;
        else if(assignment.value("unassigned")==true)result.kind=Kind::Unassigned;
        else {
            result.kind=Kind::Command;result.commandId=assignment.value("command").toString();
            if(!capability)result.reason="command-capability-unavailable";
            else {
                const auto checked=capability(assignment);
                result.commandSupported=checked.supported;result.commandContext=checked.nativeContext;result.reason=checked.reason;
                result.continuous=checked.continuous;
                if(!checked.supported && result.reason.isEmpty())result.reason="command-not-supported";
            }
        }
        return result;
    }
};
} // namespace Unbound
