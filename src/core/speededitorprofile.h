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
        if(value.contains("disabled"))return value.size()==1 && value["disabled"]==true?QString():QString("Disabled must be an exclusive true assignment.");
        if(value.contains("native"))return value.size()==1 && value["native"]==true?QString():QString("Native must be an exclusive true assignment.");
        if(!fields(value,{"command","target","units","increment"}) ||
           !value["command"].isString() || value["command"].toString().trimmed().isEmpty() ||
           value["command"].toString().size()>512)return "Invalid device command identity.";
        for(const auto field:{"target","units"})if(value.contains(field) &&
            (!value[field].isString() || value[field].toString().size()>512))return "Invalid command target or units.";
        if(value.contains("increment") && (!value["increment"].isDouble() ||
            !std::isfinite(value["increment"].toDouble()) || value["increment"].toDouble()<=0))
            return "Device increments must be positive finite values.";
        return {};
    }
    static int controlsVersion(const QJsonObject &controls) {
        for(auto it=controls.begin();it!=controls.end();++it) {
            const auto control=it.value().toObject();
            if(control["behavior"]=="modifier" || control.contains("modifiers"))return 2;
            const auto gestures=it.value().toObject()["gestures"].toObject();
            for(auto gesture=gestures.begin();gesture!=gestures.end();++gesture)
                if(gesture.value().toObject().contains("disabled") || gesture.value().toObject().contains("native"))return 2;
        }
        return 1;
    }
    static QString validateGestures(const QJsonObject &assignments,const QString &behavior) {
        for(auto assignment=assignments.begin();assignment!=assignments.end();++assignment) {
            if(!gestures(behavior).contains(assignment.key()) || !assignment.value().isObject())
                return "Gesture does not belong to this button behavior.";
            const auto error=validateAssignment(assignment.value().toObject());if(!error.isEmpty())return error;
        }
        return {};
    }
    static QString validateControls(const QJsonObject &controls) {
        const auto ids=speedEditorControlIds();
        for(auto it=controls.begin();it!=controls.end();++it) {
            if(!ids.contains(it.key()) || !it.value().isObject())return "Unknown or invalid Speed Editor control.";
            const auto control=it.value().toObject();
            const auto behavior=control["behavior"].toString();
            if(!fields(control,{"behavior","gestures","modifiers","previous_behavior"}) ||
               (behavior!="actions" && behavior!="mode" && behavior!="modifier") ||
               (it.key()=="dial" && behavior!="mode") || !control["gestures"].isObject())return "Invalid device button behavior.";
            const auto previous=control["previous_behavior"].toString();
            if((behavior=="modifier" && previous!="actions" && previous!="mode") ||
               (behavior!="modifier" && control.contains("previous_behavior")))return "Invalid retained modifier behavior.";
            const auto type=behavior=="modifier"?previous:behavior;
            auto error=validateGestures(control["gestures"].toObject(),type);if(!error.isEmpty())return error;
            if(control.contains("modifiers") && !control["modifiers"].isObject())return "Invalid modifier assignments.";
            const auto layers=control["modifiers"].toObject();
            for(auto layer=layers.begin();layer!=layers.end();++layer) {
                if(!ids.contains(layer.key()) || layer.key()=="dial" || layer.key()==it.key() || !layer.value().isObject())
                    return "Invalid modifier key.";
                error=validateGestures(layer.value().toObject(),type);if(!error.isEmpty())return error;
            }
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
