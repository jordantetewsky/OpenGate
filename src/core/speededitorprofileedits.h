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
            if(old!=type){control["gestures"]=QJsonObject{};control.remove("modifiers");}
            control.remove("previous_behavior");
        }
        control["behavior"]=type;
        if(!control.contains("gestures"))control["gestures"]=QJsonObject{};
        put(controls,key,control);return controls;
    }
    static QJsonObject assign(QJsonObject controls,const QString &key,const QString &gesture,
                              const QJsonObject &assignment,const QString &modifier) {
        auto control=controls.value(key).toObject();
        if(!control.contains("behavior"))control["behavior"]=SpeedEditorProfile::defaultBehavior(key);
        if(!control.contains("gestures"))control["gestures"]=QJsonObject{};
        auto layers=control.value("modifiers").toObject();
        auto bindings=modifier.isEmpty()?control["gestures"].toObject():layers[modifier].toObject();
        if(assignment.isEmpty())bindings.remove(gesture);else bindings[gesture]=assignment;
        if(modifier.isEmpty())control["gestures"]=bindings;
        else {
            if(bindings.isEmpty())layers.remove(modifier);else layers[modifier]=bindings;
            if(layers.isEmpty())control.remove("modifiers");else control["modifiers"]=layers;
        }
        put(controls,key,control);return controls;
    }
    static QStringList dependents(const QJsonObject &controls,const QString &modifier) {
        QStringList result;
        for(auto it=controls.begin();it!=controls.end();++it)
            if(!it.value().toObject()["modifiers"].toObject()[modifier].toObject().isEmpty())result.append(it.key());
        return result;
    }
private:
    static void put(QJsonObject &controls,const QString &key,const QJsonObject &control) {
        if(control["behavior"]==SpeedEditorProfile::defaultBehavior(key) && control["gestures"].toObject().isEmpty() &&
           control["modifiers"].toObject().isEmpty())controls.remove(key);
        else controls[key]=control;
    }
};
}
