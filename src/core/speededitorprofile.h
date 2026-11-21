// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorcontrols.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QHash>
#include <QRegularExpression>
#include <cmath>

namespace Unbound {
// Device profile schema and native inheritance; no UI, file IO or dispatch.
struct SpeedEditorProfile {
    static QString nativeId() {return "native";}
    static QString nativeName() {return "Native Speed Editor";}
    static QJsonObject native() {return {{"id",nativeId()},{"name",nativeName()},{"controls",QJsonObject{}}};}
    static QString defaultBehavior(const QString &key) {
        return speedEditorNativeMode(key) || key=="dial" ? "mode" : "actions";
    }
    static QStringList gestures(const QString &behavior) {
        if(behavior=="modifier")return {};
        return behavior=="mode" ? QStringList{"left","right"} :
            QStringList{"press","double_press","hold","hold_left","hold_right"};
    }
    static QString gestureLabel(const QString &gesture) {
        const QHash<QString,QString> labels{{"press","Single press"},{"double_press","Double press"},
            {"hold","Hold"},{"hold_left","Hold + dial left"},{"hold_right","Hold + dial right"},
            {"left","Dial left"},{"right","Dial right"}};
        return labels.value(gesture,gesture);
    }
    static bool fields(const QJsonObject &object,const QStringList &allowed) {
        for(auto it=object.begin();it!=object.end();++it)if(!allowed.contains(it.key()))return false;
        return true;
    }
    static QString validateAssignment(const QJsonObject &value) {
        // Absence means Native. Unknown command IDs are preserved, never remapped
        // by display label or silently replaced. Availability is a catalog concern.
        if(value.contains("unassigned"))return value.size()==1 && value["unassigned"]==true?QString():QString("Unassigned must be an exclusive true assignment.");
        if(value.contains("disabled"))return value.size()==1 && value["disabled"]==true?QString():QString("Disabled must be an exclusive true assignment.");
        if(value.contains("native"))return value.size()==1 && value["native"]==true?QString():QString("Native must be an exclusive true assignment.");
        if(!fields(value,{"command","target","units","increment","repeat_per_second"}) ||
           !value["command"].isString() || value["command"].toString().trimmed().isEmpty() ||
           value["command"].toString().size()>2048)return "Invalid device command identity.";
        for(const auto field:{"target","units"})if(value.contains(field) &&
            (!value[field].isString() || value[field].toString().size()>512))return "Invalid command target or units.";
        if(value.contains("increment") && (!value["increment"].isDouble() ||
            !std::isfinite(value["increment"].toDouble()) || value["increment"].toDouble()<=0))
            return "Device increments must be positive finite values.";
        if(value.contains("repeat_per_second")) {
            const auto rate=value["repeat_per_second"].toDouble(-1);
            if(!value["repeat_per_second"].isDouble() || !std::isfinite(rate) || rate<1 || rate>60 || std::floor(rate)!=rate)
                return "Hold repeat rate must be a whole number from 1 to 60 per second.";
        }
        return {};
    }
    static bool containsRepeat(const QJsonObject &object) {
        if(object.contains("repeat_per_second"))return true;
        for(auto it=object.begin();it!=object.end();++it)
            if(it.value().isObject() && containsRepeat(it.value().toObject()))return true;
        return false;
    }
    static int controlsVersion(const QJsonObject &controls) {
        if(containsRepeat(controls))return 4;
        int version=1;
        for(auto it=controls.begin();it!=controls.end();++it) {
            const auto control=it.value().toObject();
            if(control.contains("contexts"))return 3;
            if(control["behavior"]=="modifier" || control.contains("modifiers"))version=qMax(version,2);
            const auto layers=control["modifiers"].toObject();
            for(auto layer=layers.begin();layer!=layers.end();++layer) {
                const auto values=layer.value().toObject();
                for(auto value=values.begin();value!=values.end();++value)
                    if(value.value().toObject().contains("unassigned"))return 3;
            }
            const auto gestures=it.value().toObject()["gestures"].toObject();
            for(auto gesture=gestures.begin();gesture!=gestures.end();++gesture)
                if(gesture.value().toObject().contains("unassigned"))return 3;
                else if(gesture.value().toObject().contains("disabled") || gesture.value().toObject().contains("native"))version=qMax(version,2);
        }
        return version;
    }
    static QString validateGestures(const QJsonObject &assignments,const QString &behavior) {
        for(auto assignment=assignments.begin();assignment!=assignments.end();++assignment) {
            if(!gestures(behavior).contains(assignment.key()) || !assignment.value().isObject())
                return "Gesture does not belong to this button behavior.";
            const auto error=validateAssignment(assignment.value().toObject());if(!error.isEmpty())return error;
            if(assignment.key()!="hold" && assignment.value().toObject().contains("repeat_per_second"))
                return "Repeating is available only for a Hold assignment.";
        }
        return {};
    }
    static QString validateControls(const QJsonObject &controls) {
        const auto ids=speedEditorControlIds();
        for(auto it=controls.begin();it!=controls.end();++it) {
            if(!ids.contains(it.key()) || !it.value().isObject())return "Unknown or invalid Speed Editor control.";
            const auto control=it.value().toObject();
            const auto behavior=control["behavior"].toString();
            if(!fields(control,{"behavior","gestures","modifiers","previous_behavior","contexts"}) ||
               (behavior!="actions" && behavior!="mode" && behavior!="modifier") ||
               (it.key()=="dial" && behavior!="mode") || !control["gestures"].isObject())return "Invalid device button behavior.";
            const auto previous=control["previous_behavior"].toString();
            if((behavior=="modifier" && previous!="actions" && previous!="mode") ||
               (behavior!="modifier" && control.contains("previous_behavior")))return "Invalid retained modifier behavior.";
            const auto type=behavior=="modifier"?previous:behavior;
            auto error=validateGestures(control["gestures"].toObject(),type);if(!error.isEmpty())return error;
            error=validateLayers(control,it.key(),type);if(!error.isEmpty())return error;
            if(control.contains("contexts") && !control["contexts"].isObject())return "Invalid assignment contexts.";
            const auto contexts=control["contexts"].toObject();
            if(contexts.size()>256)return "Too many assignment contexts.";
            for(auto context=contexts.begin();context!=contexts.end();++context) {
                if(!validContext(context.key()) || !context.value().isObject())return "Invalid native assignment context.";
                const auto value=context.value().toObject();
                if(!fields(value,{"gestures","modifiers"}) || !value["gestures"].isObject())return "Invalid contextual assignments.";
                error=validateGestures(value["gestures"].toObject(),type);if(!error.isEmpty())return error;
                error=validateLayers(value,it.key(),type);if(!error.isEmpty())return error;
            }
        }
        return {};
    }
    static bool validContext(const QString &context) {
        if(context.trimmed().isEmpty() || context.size()>512)return false;
        for(const auto character:context)if(character.category()==QChar::Other_Control)return false;
        return true; // Native stable IDs are opaque, not translated labels or paths.
    }
    // A projection for editing one explicit native scope; it does not invent
    // dispatch precedence or inherit application bindings into another panel.
    static QJsonObject controlsForContext(QJsonObject controls,const QString &context) {
        if(context.isEmpty())return controls;
        for(auto it=controls.begin();it!=controls.end();++it) {
            auto control=it.value().toObject();const auto local=control["contexts"].toObject()[context].toObject();
            control["gestures"]=local["gestures"].toObject();
            control["modifiers"]=local["modifiers"].toObject();control.remove("contexts");it.value()=control;
        }
        return controls;
    }
    // Display explicit panel overrides over Application assignments. This is an
    // editor projection only; runtime focus/dispatch remains a separate gate.
    static QJsonObject previewControls(QJsonObject controls,const QString &context) {
        if(context.isEmpty())return controls;
        const auto merge=[](QJsonObject base,const QJsonObject &overrides){
            for(auto it=overrides.begin();it!=overrides.end();++it)base[it.key()]=it.value();
            return base;
        };
        for(auto it=controls.begin();it!=controls.end();++it) {
            auto control=it.value().toObject();const auto local=control["contexts"].toObject()[context].toObject();
            control["gestures"]=merge(control["gestures"].toObject(),local["gestures"].toObject());
            auto layers=control["modifiers"].toObject();const auto overrides=local["modifiers"].toObject();
            for(auto layer=overrides.begin();layer!=overrides.end();++layer)
                layers[layer.key()]=merge(layers[layer.key()].toObject(),layer.value().toObject());
            control["modifiers"]=layers;control.remove("contexts");it.value()=control;
        }
        return controls;
    }
    static QString validateLayers(const QJsonObject &control,const QString &key,const QString &type) {
        if(control.contains("modifiers") && !control["modifiers"].isObject())return "Invalid modifier assignments.";
        const auto ids=speedEditorControlIds();
        const auto layers=control["modifiers"].toObject();
        for(auto layer=layers.begin();layer!=layers.end();++layer) {
            if(!ids.contains(layer.key()) || layer.key()=="dial" || layer.key()==key || !layer.value().isObject())
                return "Invalid modifier key.";
            const auto error=validateGestures(layer.value().toObject(),type);if(!error.isEmpty())return error;
        }
        return {};
    }
    static QString validate(const QJsonObject &profile) {
        static const QRegularExpression id("^[A-Za-z0-9][A-Za-z0-9_-]{0,127}$");
        const auto name=profile["name"].toString();
        if(!fields(profile,{"id","name","controls"}) || !id.match(profile["id"].toString()).hasMatch() ||
           name.trimmed().isEmpty() || name.size()>128 || !profile["controls"].isObject())return "Invalid Speed Editor profile.";
        if(profile["id"]==nativeId() || name.trimmed().compare(nativeName(),Qt::CaseInsensitive)==0)
            return "Native Speed Editor is read-only.";
        return validateControls(profile["controls"].toObject());
    }
};
}
