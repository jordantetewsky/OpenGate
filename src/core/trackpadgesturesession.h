// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturebindings.h"
#include <QHash>

namespace Unbound {
// One gesture's immutable binding context, direction-specific single invocation,
// and explicitly enabled repeat cadence. No host command executes here.
class TrackpadGestureSession {
public:
    struct Route {enum Kind {None,Jog,Command,AudioLevel,MoveClips,Roll,TrimIn,TrimOut,MouseDrag} kind=None;QString id;QString label;};
    void begin(QJsonObject bindings,int fingers,QString scope,QString selection={},Route::Kind editPoint=Route::None,bool combined=false) {
        end();this->combined=combined;this->editPoint=editPoint;this->fingers=fingers;this->scope=std::move(scope);this->selection=selection.isEmpty()?this->scope.split(':').last().split('+').last():selection;
        for(const auto &gesture:TrackpadGestureBindings::gestures()) {
            const auto direction=combined?TrackpadGestureBindings::horizontalDirection(gesture):gesture;
            if(!resolved.contains(direction))resolved.insert(direction,TrackpadGestureBindings::resolve(bindings,fingers,this->scope,direction,combined));
        }
    }
    void end(){resolved.clear();fingers=0;scope="default";invoked.clear();lastCommandTime=0;custom=false;editPoint=Route::None;}
    bool usedCustom() const {return custom;}
    Route resolve(const QString &gesture,double now) {
        if(!fingers)return {};
        const auto direction=combined?TrackpadGestureBindings::horizontalDirection(gesture):gesture;
        const auto binding=resolved.value(direction);
        const auto type=binding["type"].toString();
        if(editPoint!=Route::None && (type=="jog" || type=="move-clips") && gesture!="up" && gesture!="down") {
            custom=true;return {editPoint,{},editPoint==Route::Roll?"Roll":editPoint==Route::TrimIn?"Trim In":"Trim Out"};
        }
        if(TrackpadGestureBindings::mouseDrag(binding)){custom=true;return {Route::MouseDrag,{},"Mouse Drag"};}
        if(type=="jog")return {Route::Jog,{},"Timeline Jog"};
        if(type=="audio-level") {
            custom=true;
            if(selection=="audio" || selection=="selected")return {Route::AudioLevel,{},"Audio Level"};
            return {Route::None,{},"Select audio clips"};
        }
        if(type=="move-clips") {
            custom=true;const auto context=selection;
            if((context=="selected" || context=="audio" || context=="video") && gesture!="up" && gesture!="down")return {Route::MoveClips,{},"Drag Selected Clips"};
            return {Route::None,{},"Select clips to move"};
        }
        if(type=="roll" || type=="trim-in" || type=="trim-out"){
            custom=true;
            if(gesture=="up" || gesture=="down")return {};
            if(type=="roll")return {Route::Roll,{},"Roll"};
            if(type=="trim-in")return {Route::TrimIn,{},"Trim In"};
            return {Route::TrimOut,{},"Trim Out"};
        }
        if(type!="command")return {Route::None,{},"Unassigned"};
        custom=true;
        const bool repeat=binding["repeat"].toBool();
        if((!repeat && invoked.contains(direction)) || (lastCommandTime && now-lastCommandTime<0.1))return {Route::None,{},TrackpadGestureBindings::commandDisplayLabel(binding)};
        invoked.insert(direction);lastCommandTime=now;
        return {Route::Command,binding["id"].toString(),TrackpadGestureBindings::commandDisplayLabel(binding)};
    }
private:
    QHash<QString,QJsonObject> resolved;
    int fingers=0;
    QString scope="default",selection="default";
    QSet<QString> invoked;
    double lastCommandTime=0;
    bool custom=false,combined=false;
    Route::Kind editPoint=Route::None;
};
}
