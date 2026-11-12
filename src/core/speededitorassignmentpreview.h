// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "speededitorprofile.h"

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
            if(behavior=="mode" && id!="dial")details.append("Jogwheel mode — press to select; remains active after release.");
            for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                const auto binding=gestures[gesture].toObject();
                const auto command=binding["command"].toString();
                const auto label=lookup(command);
                const auto title=command.isEmpty()?QString("Native"):label.isEmpty()?QString("Unavailable: ")+command:label;
                auto line=SpeedEditorProfile::gestureLabel(gesture)+": "+title;
                for(const auto field:{"target","units"})if(!binding[field].toString().isEmpty())line+=" · "+binding[field].toString();
                if(binding.contains("increment"))line+=" · increment "+QString::number(binding["increment"].toDouble());
                details.append(line);
                if(behavior=="mode")summary.append((gesture=="left"?QString::fromUtf8("◀ "):QString::fromUtf8("▶ "))+title);
                else if(!command.isEmpty() && summary.isEmpty())summary.append(gesture=="press"?title:SpeedEditorProfile::gestureLabel(gesture)+": "+title);
            }
            if(gestures.isEmpty())summary.clear();
            if(behavior=="mode" && id!="dial")details.append("Red indicator marks a mode assignment; live state is not shown.");
            button->setAssignmentPreview(summary.join('\n'),details.join('\n'),behavior=="mode" && id!="dial");
        }
    }
};
}
