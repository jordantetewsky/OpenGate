// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "speededitorprofile.h"
#include "speededitornativecommands.h"
#include "speededitordialcommands.h"

namespace Unbound {
// Formats the current profile into diagram labels and complete hover details.
// Drawing, native command lookup, persistence and hardware state stay external.
struct SpeedEditorAssignmentPreview {
    using Label=std::function<QString(const QString &)>;
    static void apply(SpeedEditorDiagram *diagram,const QJsonObject &profile,const Label &lookup) {
        const auto controls=profile["controls"].toObject();
        for(const auto &id:diagram->keyIds()) {
            const auto button=diagram->button(id);const auto control=controls[id].toObject();
            const auto behavior=control["behavior"].toString(SpeedEditorProfile::defaultBehavior(id));
            const auto gestures=control["gestures"].toObject();
            QStringList details{button->text().simplified()},summary;
            QString primary,secondary=behavior=="actions"?button->secondaryLegend():QString();
            if(behavior=="modifier") {
                button->setAssignmentPreview("Modifier",QString(),details.first()+"\nHold to access alternate Speed Editor functions. Release to return to normal functions. This key's previous action is retained but inactive.",false);
                continue;
            }
            if(behavior=="mode" && id!="dial")details.append("Jogwheel mode — press to select; remains active after release.");
            for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                const auto binding=gestures[gesture].toObject();
                const auto command=binding["command"].toString();
                const bool disabled=binding["disabled"]==true,unassigned=binding["unassigned"]==true;
                const auto label=lookup(command);
                const auto title=unassigned?QString("Unassigned"):disabled?QString("Disabled"):command.isEmpty()?SpeedEditorNativeCommands::nativeLabel(id,gesture):label.isEmpty()?QString("Unavailable: ")+command:label;
                auto line=SpeedEditorProfile::gestureLabel(gesture)+": "+title;
                for(const auto field:{"target","units"})if(!binding[field].toString().isEmpty())line+=" · "+binding[field].toString();
                if(binding.contains("increment"))line+=" · increment "+QString::number(binding["increment"].toDouble());
                details.append(line);
                if(behavior=="mode")summary.append((gesture=="left"?QString::fromUtf8("◀ "):QString::fromUtf8("▶ "))+title);
                else if(disabled || unassigned || !command.isEmpty()) {
                    if(gesture=="press")primary=title;
                    else if(gesture=="double_press")secondary=title;
                }
            }
            if(gestures.isEmpty())summary.clear();
            const auto hold=gestures["hold"].toObject()["command"].toString();
            if(behavior=="actions" && !hold.isEmpty() &&
               (primary.isEmpty() || primary=="Unassigned" || primary=="Disabled")) {
                primary=lookup(hold);
                if(primary.isEmpty())primary=hold;
                if(secondary.isEmpty() || secondary=="Unassigned" || secondary=="Disabled")
                    secondary=SpeedEditorDialCommands::contains(hold) || SpeedEditorDialCommands::clipColor(hold) ||
                        hold.contains("Marker Color")?"Hold + dial":"Hold";
            } else if(behavior=="actions" && !hold.isEmpty() && (secondary=="Unassigned" || secondary=="Disabled")) {
                secondary=lookup(hold);
            }
            const auto modifiers=control["modifiers"].toObject();
            for(auto modifier=modifiers.begin();modifier!=modifiers.end();++modifier) {
                const bool active=controls[modifier.key()].toObject()["behavior"]=="modifier";
                details.append("While "+speedEditorControlName(modifier.key())+" is held"+(active?"":" (inactive)"));
                const auto bindings=modifier.value().toObject();
                for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                    const auto binding=bindings[gesture].toObject();const auto command=binding["command"].toString();
                    const auto label=lookup(command);
                    const auto title=binding.isEmpty()?QString("Use normal assignment"):binding["disabled"]==true?QString("Disabled"):
                        command.isEmpty()?QString("Native"):label.isEmpty()?QString("Unavailable: ")+command:label;
                    details.append(SpeedEditorProfile::gestureLabel(gesture)+": "+title);
                }
            }
            if(behavior=="mode" && id!="dial")details.append("Red indicator marks a mode assignment; live state is not shown.");
            button->setAssignmentPreview(behavior=="mode"?summary.join('\n'):primary,secondary,details.join('\n'),behavior=="mode" && id!="dial");
        }
    }
};
}
