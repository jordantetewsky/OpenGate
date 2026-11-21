// SPDX-License-Identifier: MIT
#pragma once
#include "speededitormonitorport.h"
#include "speededitorruntimebindings.h"
#include "speededitornativecommands.h"
namespace Unbound {
// Formats the committed mappings using the same context/modifier resolver as
// execution. Labels are presentation only and never become command identities.
struct SpeedEditorMonitorProjection {
    struct Row {QString key,name,behavior;QStringList assignments;};
    QList<Row> rows;
    QJsonObject preview;
    QString reason;
    static SpeedEditorMonitorProjection make(const SpeedEditorMonitor::Mapping &mapping,const QStringList &held) {
        SpeedEditorMonitorProjection result;
        SpeedEditorRuntimeBindings bindings(mapping.profile,[](const QJsonObject &){return SpeedEditorRuntimeBindings::CommandCapability{true,{},{}};});
        if(!bindings.valid()){result.reason=bindings.error();return result;}
        QStringList modifiers;
        for(const auto &key:held)if(bindings.role(key)==SpeedEditorRuntimeBindings::Role::Modifier)modifiers.append(key);
        QJsonObject controls;
        for(const auto &key:speedEditorControlIds()) {
            const auto role=bindings.role(key);
            const auto behavior=role==SpeedEditorRuntimeBindings::Role::Modifier?QString("modifier"):
                role==SpeedEditorRuntimeBindings::Role::Mode?QString("mode"):QString("actions");
            Row row{key,speedEditorControlName(key),behavior,{}};QJsonObject gestures;
            for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                const auto value=bindings.resolve(key,gesture,mapping.priority,modifiers);
                QString title;
                switch(value.kind) {
                case SpeedEditorRuntimeBindings::Kind::Native:title=SpeedEditorNativeCommands::nativeLabel(key,gesture);break;
                case SpeedEditorRuntimeBindings::Kind::Disabled:title="Disabled";break;
                case SpeedEditorRuntimeBindings::Kind::Unassigned:title="Unassigned";break;
                case SpeedEditorRuntimeBindings::Kind::Command: {
                    const auto native=SpeedEditorNativeCommands::label(value.commandId);
                    title=mapping.labels.value(value.commandId,native.isEmpty()?"Unavailable: "+value.commandId:native);break;
                }
                default:
                    title="Unavailable";
                    result.reason=value.reason=="multiple-modifiers-have-no-defined-binding"?
                        "Two modifiers are held. Release one to see its assignments.":"Assignments are unavailable in this context.";
                    break;
                }
                row.assignments.append(title);gestures.insert(gesture,value.assignment);
            }
            controls.insert(key,QJsonObject{{"behavior",behavior},{"gestures",gestures}});result.rows.append(row);
        }
        result.preview=mapping.profile;result.preview.insert("controls",controls);return result;
    }
};
}
