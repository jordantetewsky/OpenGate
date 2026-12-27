// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturebindings.h"
#include "trackpaddragmotion.h"
#include <optional>
#include <QHash>

namespace Unbound {
// One gesture's immutable binding context, direction-specific single invocation,
// and explicitly enabled repeat cadence. No host command executes here.
class TrackpadGestureSession {
public:
    struct Route {
        enum Kind {None,Jog,Command,AudioLevel,MoveClips,Roll,TrimIn,TrimOut,MouseDrag,ClipDrag,VerticalDrag} kind=None;
        QString id,label;
        int horizontalToVertical=0;
    };
    struct Drag {
        TrackpadDragMotion::Mode mode;
        int key=0;
        int conversion=0;
        bool nativeHorizontal=false;
        bool returnToNative=false;
    };
    // A paired move and its held direction share a press whichever starts first.
    std::optional<Drag> drag(const QJsonObject &bindings,const Route &action,const QString &gesture,
                            int key,bool inverted,bool portable) const {
        using Mode=TrackpadDragMotion::Mode;
        if(action.kind==Route::MouseDrag)return Drag{Mode::Free};
        if(action.kind==Route::VerticalDrag) {
            const int conversion=action.horizontalToVertical*(inverted?-1:1);
            const bool switchable=conversion && releaseToHorizontal(bindings,key,gesture);
            return Drag{Mode::Vertical,switchable?key:0,conversion,false,
                        switchable && !portable && releasedType(bindings,key,gesture)=="move-clips"};
        }
        if(action.kind!=Route::MoveClips && action.kind!=Route::ClipDrag)return {};
        const int conversion=dragConversion(bindings,key,gesture)*(inverted?-1:1);
        if(conversion || action.kind==Route::ClipDrag)
            return Drag{Mode::Switchable,key,conversion,action.kind==Route::MoveClips && !portable};
        if(portable)return Drag{Mode::Horizontal};
        return {};
    }
    void begin(QJsonObject bindings,int fingers,QString scope,QString selection={},Route::Kind editPoint=Route::None,
               bool combined=false,int dragKey=0) {
        end();this->combined=combined;this->editPoint=editPoint;this->fingers=fingers;this->scope=std::move(scope);this->selection=selection.isEmpty()?this->scope.split(':').last().split('+').last():selection;
        for(const auto &gesture:TrackpadGestureBindings::gestures()) {
            const auto direction=combined?TrackpadGestureBindings::horizontalDirection(gesture):gesture;
            if(!resolved.contains(direction)) {
                QString source;
                resolved.insert(direction,TrackpadGestureBindings::resolve(bindings,fingers,this->scope,direction,combined,&source,modifierName(dragKey)));
                sources.insert(direction,source);
            }
        }
    }
    void end(){sources.clear();resolved.clear();fingers=0;scope="default";invoked.clear();lastCommandTime=0;lastNavigation.clear();custom=false;editPoint=Route::None;}
    QString source(const QString &gesture) const {
        return sources.value(combined?TrackpadGestureBindings::horizontalDirection(gesture):gesture);
    }
    bool usedCustom() const {return custom;}
    // Read only the current gesture's modifier layer. This is evaluated at
    // admission, never for every contact sample or for unrelated commands.
    int dragConversion(const QJsonObject &bindings,int key,const QString &gesture) const {
        const auto modifier=modifierName(key);
        if(modifier.isEmpty())return 0;
        const auto layer=scope.section(':',-1);
        const auto modified=TrackpadGestureBindings::combinedLayer(modifier,selection);
        const auto context=scope.left(scope.size()-layer.size())+modified;
        const auto type=TrackpadGestureBindings::resolve(bindings,fingers,context,gesture,combined,nullptr,modifier)["type"].toString();
        if(TrackpadGestureBindings::verticalDragLabel(type).isEmpty())return 0;
        return verticalConversion(gesture,type);
    }
    static QString modifierName(int key) {
        if(key==Qt::Key_Shift)return "shift";
        if(key==Qt::Key_Alt)return "option";
        if(key==Qt::Key_Control)return "command";
        if(key==Qt::Key_Meta)return "control";
        return {};
    }
    bool releaseToHorizontal(const QJsonObject &bindings,int key,const QString &gesture) const {
        const auto type=releasedType(bindings,key,gesture);
        return type=="clip-drag" || type=="move-clips";
    }
    QString releasedType(const QJsonObject &bindings,int key,const QString &gesture) const {
        const auto modifier=modifierName(key);
        if(modifier.isEmpty() || scope.section(':',-1)!=TrackpadGestureBindings::combinedLayer(modifier,selection))return {};
        const auto base=scope.contains(':')?scope.section(':',0,-2)+":"+selection:selection;
        return TrackpadGestureBindings::resolve(bindings,fingers,base,gesture,combined)["type"].toString();
    }
    Route resolve(const QString &gesture,double now) {
        if(!fingers)return {};
        const auto direction=combined?TrackpadGestureBindings::horizontalDirection(gesture):gesture;
        const auto binding=resolved.value(direction);
        const auto type=binding["type"].toString();
        if(editPoint!=Route::None && (type=="jog" || type=="move-clips") && gesture!="up" && gesture!="down") {
            custom=true;return {editPoint,{},editPoint==Route::Roll?"Roll":editPoint==Route::TrimIn?"Trim In":"Trim Out"};
        }
        if(TrackpadGestureBindings::mouseDrag(binding)){custom=true;return {Route::MouseDrag,{},"Mouse Drag"};}
        const auto verticalLabel=TrackpadGestureBindings::verticalDragLabel(type);
        if(!verticalLabel.isEmpty()) {
            custom=true;
            return {Route::VerticalDrag,{},verticalLabel,verticalConversion(direction,type)};
        }
        if(type=="vertical-drag") {
            custom=true;
            return {Route::VerticalDrag,{},"Vertical Clip Drag"};
        }
        if(type=="clip-drag") {
            custom=true;
            return {Route::ClipDrag,{},"Drag Clips"};
        }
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
        const auto id = binding["id"].toString();
        const bool navigation = TrackpadGestureBindings::navigationCommand(id);
        const bool repeat = navigation || binding["repeat"].toBool();
        // Motion drives each step. No timer can advance a stationary or lifted hand.
        const bool reversed = navigation && !lastNavigation.isEmpty() && lastNavigation != id;
        const auto label = TrackpadGestureBindings::commandDisplayLabel(binding);
        if ((!repeat && invoked.contains(direction)) ||
            (!reversed && lastCommandTime && now - lastCommandTime < 0.1))
            return {Route::None, {}, label};
        invoked.insert(direction);
        lastNavigation = navigation ? id : QString();
        lastCommandTime = now;
        return {Route::Command, id, label};
    }
private:
    QHash<QString,QString> sources;
    static int verticalConversion(const QString &gesture,const QString &type) {
        const bool forward=TrackpadGestureBindings::horizontalDirection(gesture)=="right";
        return forward==(type=="vertical-drag-up")?1:-1;
    }
    QHash<QString,QJsonObject> resolved;
    int fingers=0;
    QString scope="default",selection="default",lastNavigation;
    QSet<QString> invoked;
    double lastCommandTime=0;
    bool custom=false,combined=false;
    Route::Kind editPoint=Route::None;
};
}
