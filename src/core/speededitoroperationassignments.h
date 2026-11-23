// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofileedits.h"
#include "speededitornativecommands.h"

namespace Unbound {
// Edits the linked rows of a continuous function as one profile change. Ordinary
// commands keep independent rows; persistence remains in SpeedEditorProfiles.
struct SpeedEditorOperationAssignments {
    static QJsonObject assign(QJsonObject controls,const QString &key,const QString &gesture,
            const QJsonObject &assignment,const QString &modifier,const QString &context) {
        const auto parts=SpeedEditorNativeCommands::operationRows(assignment.value("command").toString(),gesture);
        if(!parts.isEmpty()) {
            for(const auto &part:parts) {
                auto value=assignment;if(part!="hold")value.remove("repeat_per_second");
                controls=SpeedEditorProfileEdits::assign(controls,key,part,value,modifier,context);
            }
            return controls;
        }
        const auto effective=SpeedEditorProfile::previewControls(controls,context).value(key).toObject();
        const auto binding=[&](const QString &part) {
            const auto modified=effective.value("modifiers").toObject().value(modifier).toObject();
            return !modifier.isEmpty() && modified.contains(part)?modified.value(part).toObject():
                effective.value("gestures").toObject().value(part).toObject();
        };
        const auto old=binding(gesture).value("command").toString();
        const auto previous=SpeedEditorNativeCommands::operationRows(old,gesture);
        for(const auto &part:previous)if(part!=gesture && binding(part).value("command").toString()==old) {
            // Replacing a continuous function with a one-shot clears its former
            // companion rows. Native/Disabled/remove applies to the linked group.
            const auto replacement=assignment.contains("command")?QJsonObject{{"unassigned",true}}:assignment;
            controls=SpeedEditorProfileEdits::assign(controls,key,part,replacement,modifier,context);
        }
        return SpeedEditorProfileEdits::assign(controls,key,gesture,assignment,modifier,context);
    }
};
}
