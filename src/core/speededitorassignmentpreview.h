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
    static void apply(SpeedEditorDiagram *diagram,const QJsonObject &profile,const Label &lookup,const Label &unavailable={}) {
        const auto controls=profile["controls"].toObject();
        for(const auto &id:diagram->keyIds()) {
            const auto button=diagram->button(id);const auto control=controls[id].toObject();
            const auto behavior=control["behavior"].toString(SpeedEditorProfile::defaultBehavior(id));
            const auto gestures=control["gestures"].toObject();
            QStringList details{button->text().simplified()},summary;
            QString primary,secondary=behavior=="actions"?button->secondaryLegend():QString();
            const auto problem=unavailable && !control.isEmpty()?unavailable(id):QString{};
            if(behavior=="modifier") {
                details.append("Hold to access alternate Speed Editor functions. Release to return to normal functions.");
                if(!problem.isEmpty())details.append(problem);
                button->setAssignmentPreview(problem.isEmpty()?"Modifier":"Inactive",{},details.join('\n'),false);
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
            if(behavior=="actions") {
                if(secondary=="Unassigned" && !primary.isEmpty() && primary!="Unassigned")secondary.clear();
                summarizeHold(gestures,lookup,primary,secondary);
            }
            const auto modifiers=control["modifiers"].toObject();
            for(auto modifier=modifiers.begin();modifier!=modifiers.end();++modifier) {
                const bool active=controls[modifier.key()].toObject()["behavior"]=="modifier";
                details.append("While "+speedEditorControlName(modifier.key())+" is held"+(active?"":" (inactive)"));
                const auto bindings=modifier.value().toObject();
                if(active && behavior=="actions" && (primary.isEmpty() || primary=="Unassigned"))
                    summarizeHold(bindings,lookup,primary,secondary);
                for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                    const auto binding=bindings[gesture].toObject();const auto command=binding["command"].toString();
                    const auto label=lookup(command);
                    const auto title=binding.isEmpty()?QString("Use normal assignment"):binding["disabled"]==true?QString("Disabled"):
                        command.isEmpty()?QString("Native"):label.isEmpty()?QString("Unavailable: ")+command:label;
                    details.append(SpeedEditorProfile::gestureLabel(gesture)+": "+title);
                }
            }
            if(behavior=="mode" && id!="dial")details.append("Red indicator marks a mode assignment; live state is not shown.");
            if(!problem.isEmpty())details.append(problem);
            const auto face=behavior=="mode"?summary.join('\n'):primary;
            button->setAssignmentPreview(problem.isEmpty()?face:QString("Inactive"),problem.isEmpty()?secondary:QString(),
                                         details.join('\n'),behavior=="mode" && id!="dial");
        }
    }
private:
    static void summarizeHold(const QJsonObject &gestures,const Label &lookup,QString &primary,QString &secondary) {
        const auto hold=gestures["hold"].toObject()["command"].toString();
        const auto left=gestures["hold_left"].toObject()["command"].toString();
        const auto right=gestures["hold_right"].toObject()["command"].toString();
        if(hold.isEmpty() && left.isEmpty() && right.isEmpty())return;
        const auto command=!hold.isEmpty()?hold:!left.isEmpty()?left:right;
        const bool dial=!left.isEmpty() || !right.isEmpty() || SpeedEditorDialCommands::contains(hold) ||
                        SpeedEditorDialCommands::clipColor(hold) || hold.contains("Marker Color");
        auto name=lookup(command);
        if(SpeedEditorDialCommands::drag(command))name="Move";
        else if(SpeedEditorDialCommands::clipColor(command))name="Clip Color";
        else if(hold.contains("Marker Color"))name="Marker Color";
        else if(!left.isEmpty() && !right.isEmpty() && left!=right)name="Dial";
        if(name.isEmpty())name=command;
        const bool holdOnly=primary.isEmpty() || primary=="Unassigned" || primary=="Disabled";
        if(holdOnly)primary=name;
        if(secondary.isEmpty() || secondary=="Unassigned" || secondary=="Disabled" ||
           !gestures["double_press"].toObject().contains("command"))
            secondary=holdOnly || dial?QString(dial?"Hold + dial":"Hold"):name;
    }
};
}
