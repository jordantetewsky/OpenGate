// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"

namespace Unbound {
// Pure profile edits: preserves inactive modifier layers and the modifier key's
// prior behavior. The existing profile owner alone validates and commits writes.
struct SpeedEditorProfileEdits {
    static QJsonObject behavior(QJsonObject controls,const QString &key,const QString &type) {
        auto control=controls.value(key).toObject();
        const auto current=control["behavior"].toString(SpeedEditorProfile::defaultBehavior(key));
        if(current==type)return controls;
        if(type=="modifier")control["previous_behavior"]=current;
        else {
            const auto old=current=="modifier"?control["previous_behavior"].toString():current;
            if(old!=type){control["gestures"]=QJsonObject{};control.remove("modifiers");control.remove("contexts");}
            control.remove("previous_behavior");
        }
        control["behavior"]=type;
        if(!control.contains("gestures"))control["gestures"]=QJsonObject{};
        put(controls,key,control);return controls;
    }
    static QJsonObject assign(QJsonObject controls,const QString &key,const QString &gesture,
                              const QJsonObject &assignment,const QString &modifier,const QString &context={}) {
        auto control=controls.value(key).toObject();
        if(!control.contains("behavior"))control["behavior"]=SpeedEditorProfile::defaultBehavior(key);
        if(!control.contains("gestures"))control["gestures"]=QJsonObject{};
        auto contexts=control.value("contexts").toObject();
        auto local=context.isEmpty()?control:contexts[context].toObject();
        auto layers=local.value("modifiers").toObject();
        auto bindings=modifier.isEmpty()?local["gestures"].toObject():layers[modifier].toObject();
        if(assignment.isEmpty())bindings.remove(gesture);else bindings[gesture]=assignment;
        if(modifier.isEmpty())local["gestures"]=bindings;
        else {
            if(bindings.isEmpty())layers.remove(modifier);else layers[modifier]=bindings;
            if(layers.isEmpty())local.remove("modifiers");else local["modifiers"]=layers;
        }
        if(context.isEmpty())control=local;
        else {
            if(!local.contains("gestures"))local["gestures"]=QJsonObject{};
            if(local["gestures"].toObject().isEmpty() && local["modifiers"].toObject().isEmpty())contexts.remove(context);
            else contexts[context]=local;
            if(contexts.isEmpty())control.remove("contexts");else control["contexts"]=contexts;
        }
        put(controls,key,control);return controls;
    }
    static QStringList dependents(const QJsonObject &controls,const QString &modifier) {
        QStringList result;
        for(auto it=controls.begin();it!=controls.end();++it) {
            const auto control=it.value().toObject();
            bool used=!control["modifiers"].toObject()[modifier].toObject().isEmpty();
            const auto contexts=control.value("contexts").toObject();
            for(auto context=contexts.begin();context!=contexts.end();++context)
                used=used || !context.value().toObject()["modifiers"].toObject()[modifier].toObject().isEmpty();
            if(used)result.append(it.key());
        }
        return result;
    }
private:
    static void put(QJsonObject &controls,const QString &key,const QJsonObject &control) {
        if(control["behavior"]==SpeedEditorProfile::defaultBehavior(key) && control["gestures"].toObject().isEmpty() &&
           control["modifiers"].toObject().isEmpty() && control["contexts"].toObject().isEmpty())controls.remove(key);
        else controls[key]=control;
    }
};
}
