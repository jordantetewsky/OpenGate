// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include <QVector>

namespace Unbound {
// Enumerate actual profile bindings once for both display and removal. The
// visible chip identifies the exact control, modifier, and native context.
struct SpeedEditorAssignmentReference {
    QString command,label,key,gesture,modifier,context;
    QString chord{};
};
inline QVector<SpeedEditorAssignmentReference> speedEditorAssignmentReferences(const QJsonObject &profile) {
    QVector<SpeedEditorAssignmentReference> references;
    const auto controls=profile["controls"].toObject();
    const auto chords=SpeedEditorChords::bindings(profile);
    for(auto it=chords.begin();it!=chords.end();++it)
        references.append({SpeedEditorChords::command(it.value().toObject()),SpeedEditorChords::label(it.key()),
                           {},{},{},{},it.key()});
    visitSpeedEditorControls([&](QString id,QString legend,QString,SpeedEditorTone,qreal,qreal,qreal=1.,qreal=1.){
        const auto control=controls[id].toObject();
        const auto append=[&](const QJsonObject &gestures,const QString &context,const QString &modifier,const QString &suffix){
            for(auto it=gestures.begin();it!=gestures.end();++it) {
                const auto command=it.value().toObject()["command"].toString();
                if(command.isEmpty())continue;
                references.append({command,legend.simplified()+" · "+SpeedEditorProfile::gestureLabel(it.key())+suffix,id,it.key(),modifier,context});
            }
        };
        append(control["gestures"].toObject(),{},{},control["behavior"]=="modifier"?" (inactive)":"");
        const auto contexts=control["contexts"].toObject();
        for(auto context=contexts.begin();context!=contexts.end();++context) {
            const auto local=context.value().toObject();
            append(local["gestures"].toObject(),context.key(),{}," · "+context.key());
            const auto modified=local["modifiers"].toObject();
            for(auto layer=modified.begin();layer!=modified.end();++layer)
                append(layer.value().toObject(),context.key(),layer.key()," · "+context.key()+" · while "+speedEditorControlName(layer.key())+" held"+
                    (controls[layer.key()].toObject()["behavior"]=="modifier" && control["behavior"]!="modifier"?"":" (inactive)"));
        }
        const auto layers=control["modifiers"].toObject();
        for(auto layer=layers.begin();layer!=layers.end();++layer)append(layer.value().toObject(),{},layer.key(),
            " · while "+speedEditorControlName(layer.key())+" held"+
            (controls[layer.key()].toObject()["behavior"]=="modifier" && control["behavior"]!="modifier"?"":" (inactive)"));
    });
    return references;
}
}
