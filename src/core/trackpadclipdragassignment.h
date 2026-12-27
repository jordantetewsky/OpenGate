// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturesession.h"

namespace Unbound {
// One explicit Timeline assignment covers both axes. Existing profiles
// still resolve individual commands through the normal scope precedence.
class TrackpadClipDragAssignment {
public:
    TrackpadClipDragAssignment(int fingers,QString selection,int key)
        :fingers(fingers),base("edit:timeline:"+selection),
         held("edit:timeline:"+TrackpadGestureBindings::combinedLayer(
             TrackpadGestureSession::modifierName(key),selection)) {}
    bool paired() const {return base!=held;}
    bool assigned(const QJsonObject &bindings) const {
        for(const auto &direction:TrackpadGestureBindings::clipDragDirections()) {
            if(type(bindings,base,direction)!="clip-drag")return false;
            if(paired() && type(bindings,held,direction)!=vertical(direction))return false;
        }
        return true;
    }
    bool replaces(const QJsonObject &bindings) const {
        for(const auto &direction:TrackpadGestureBindings::clipDragDirections()) {
            const auto plain=type(bindings,base,direction);
            if(!plain.isEmpty() && plain!="none" && plain!="move-clips" && plain!="clip-drag")return true;
            if(!paired())continue;
            const auto modified=type(bindings,held,direction);
            if(!modified.isEmpty() && modified!="none" && modified!=vertical(direction))return true;
        }
        return false;
    }
    void apply(QJsonObject &bindings,bool remove) const {
        for(const auto &direction:TrackpadGestureBindings::clipDragDirections()) {
            TrackpadGestureBindings::assign(bindings,fingers,base,direction,
                remove?QJsonObject{}:TrackpadGestureBindings::clipDragBinding());
            if(paired())TrackpadGestureBindings::assign(bindings,fingers,held,direction,
                remove?QJsonObject{}:QJsonObject{{"type",vertical(direction)}});
        }
    }
private:
    int fingers;
    QString base,held;
    QString type(const QJsonObject &bindings,const QString &scope,const QString &direction) const {
        return TrackpadGestureBindings::explicitBinding(bindings,fingers,scope,direction)["type"].toString();
    }
    static QString vertical(const QString &direction) {
        return TrackpadGestureBindings::horizontalDirection(direction)=="left"?"vertical-drag-down":"vertical-drag-up";
    }
};
}
