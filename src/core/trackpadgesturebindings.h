// SPDX-License-Identifier: MIT
#pragma once
#include <QJsonObject>
#include <QSet>
#include <QStringList>

namespace Unbound {
// Persistent six-direction assignments with explicit per-context inheritance.
// Command IDs are copied from Resolve's native catalog; labels are display only.
class TrackpadGestureBindings {
public:
    static bool navigationCommand(const QString &id) {
        return id == "controlClipPrev" || id == "controlClipNext" ||
               id == "controlMarkersPrev" || id == "controlMarkersNext";
    }
    static QString commandDisplayLabel(const QJsonObject &binding) {
        const auto id=binding["id"].toString();
        if(id=="controlMarkersPrev")return QStringLiteral("Previous Marker");
        if(id=="controlMarkersNext")return QStringLiteral("Next Marker");
        if(id=="controlClipPrev")return QStringLiteral("Previous Clip (Edit Point)");
        if(id=="controlClipNext")return QStringLiteral("Next Clip (Edit Point)");
        if(id=="trimExtendEditSelectionToPreviousEdit")return QStringLiteral("Extend Edit Selection to Previous Edit");
        if(id=="trimExtendEditSelectionToNextEdit")return QStringLiteral("Extend Edit Selection to Next Edit");
        return binding["label"].toString();
    }
    static QStringList gestures(){return {"left","right","up","down","clockwise","counterclockwise"};}
    static QStringList scopes(){return {"default","audio","video","selected","shift","option","control","command"};}
    static QStringList pages(){return {"edit","cut","color","fairlight","media","fusion","deliver","photo"};}
    static QStringList panels(){return {"any","timeline","viewer","media-pool","inspector","mixer","color-wheels"};}
    static QString contextKey(const QString &page,const QString &panel,const QString &scope) {
        if(page=="edit" && panel=="any")return scope;
        return page+":"+panel+":"+scope;
    }
    static bool selectionLayer(const QString &key){return key=="audio" || key=="video" || key=="selected";}
    static QString combinedLayer(const QString &modifier,const QString &selection) {
        if(modifier.isEmpty())return selection;
        return selectionLayer(selection)?modifier+"+"+selection:modifier;
    }
    static bool validLayer(const QString &key){
        if(scopes().contains(key))return true;
        auto parts=key.split('+');const QStringList modifiers{"shift","control","option","command"};QStringList canonical;
        const auto selection=selectionLayer(parts.last())?parts.takeLast():QString();
        for(const auto &modifier:modifiers)if(parts.contains(modifier))canonical.append(modifier);
        return !canonical.isEmpty() && canonical==parts && combinedLayer(canonical.join("+"),selection)==key;
    }
    static bool validScope(const QString &key) {
        if(validLayer(key))return true;
        const auto parts=key.split(':');
        return parts.size()==3 && pages().contains(parts[0]) && panels().contains(parts[1]) && validLayer(parts[2]);
    }
    static QString group(int fingers){return fingers==4?QStringLiteral("four"):QStringLiteral("three");}
    static QJsonObject nativeDefault(const QString &gesture) {
        return {{"type",gesture=="up" || gesture=="down"?"none":"jog"}};
    }
    static QJsonObject explicitBinding(const QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture) {
        return bindings[group(fingers)].toObject()[scope].toObject()[gesture].toObject();
    }
    static QJsonObject mouseDragBinding(){return {{"type","command"},{"id","opengate.trackpad.mouse-drag"},{"label","Mouse Drag"},{"repeat",false}};}
    static bool mouseDrag(const QJsonObject &binding){return binding["type"]=="command" && binding["id"]=="opengate.trackpad.mouse-drag";}
    static QJsonObject clipDragBinding() { return {{"type","clip-drag"}}; }
    static QStringList clipDragDirections() { return {"left","right","counterclockwise","clockwise"}; }
    // These actions are trackpad-only. A binding stores the requested
    // destination, independently of the gesture used to reach it.
    static const QVector<QPair<QString,QString>> &verticalDragCommands() {
        static const QVector<QPair<QString,QString>> commands{
            {"vertical-drag-down","Vertical Drag Down"},
            {"vertical-drag-up","Vertical Drag Up"}};
        return commands;
    }
    static QString verticalDragLabel(const QString &type) {
        for(const auto &entry:verticalDragCommands())
            if(entry.first==type)return entry.second;
        return {};
    }
    static QString horizontalDirection(const QString &gesture) {
        if(gesture=="counterclockwise")return "left";
        if(gesture=="clockwise")return "right";
        return gesture;
    }
    static QString rotationDirection(const QString &gesture) {
        if(gesture=="left")return "counterclockwise";
        if(gesture=="right")return "clockwise";
        return gesture;
    }
    static QJsonObject pairedBinding(const QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture) {
        const auto linear=explicitBinding(bindings,fingers,scope,horizontalDirection(gesture));
        const auto circular=explicitBinding(bindings,fingers,scope,rotationDirection(horizontalDirection(gesture)));
        if(!circular.isEmpty() && circular["type"]!="none")return circular;
        if(!linear.isEmpty())return linear;
        return circular;
    }
    static bool hasDistinctPairs(const QJsonObject &bindings,int fingers) {
        const auto layers=bindings[group(fingers)].toObject();
        for(const auto &scope:layers.keys())for(const auto &direction:QStringList{"left","right"}) {
            const auto linear=explicitBinding(bindings,fingers,scope,direction),circular=explicitBinding(bindings,fingers,scope,rotationDirection(direction));
            if(!linear.isEmpty() && !circular.isEmpty() && linear["type"]!="none" && circular["type"]!="none" && linear!=circular)return true;
        }
        return false;
    }
    static QJsonObject resolve(const QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture,
                               bool combined=false,QString *source=nullptr,const QString &dragModifier={}) {
        if(source)source->clear();
        const auto parts=scope.split(':');
        const auto page=parts.size()==3?parts[0]:QString("edit");
        const auto panel=parts.size()==3?parts[1]:QString("any");
        const auto context=parts.size()==3?parts[2]:scope;
        auto keys=context.split('+');const auto selection=selectionLayer(keys.last())?keys.takeLast():QString("default");
        const auto modifier=keys.join("+")=="default"?QString():keys.join("+");
        QStringList candidates;
        const auto append=[&](const QString &layer,const QString &fallback=QString()) {
            candidates.append(contextKey(page,panel,layer));
            if(!fallback.isEmpty())candidates.append(contextKey(page,panel,fallback));
            candidates.append(contextKey(page,"any",layer));
            if(!fallback.isEmpty())candidates.append(contextKey(page,"any",fallback));
        };
        const bool specific=selection=="audio" || selection=="video";
        if(!modifier.isEmpty() && selectionLayer(selection))append(combinedLayer(modifier,selection),specific?combinedLayer(modifier,"selected"):QString());
        if(!modifier.isEmpty())append(modifier);
        if(selectionLayer(selection))append(selection,specific?QString("selected"):QString());
        append("default");
        for(const auto &candidate:candidates) {
            const auto value=combined?pairedBinding(bindings,fingers,candidate,gesture):explicitBinding(bindings,fingers,candidate,gesture);
            if(!value.isEmpty()) {
                // Older profiles recorded the entire held layer as empty slots.
                // A complete Move Clips assignment still owns its drag key.
                if(page=="edit" && panel=="timeline" && !dragModifier.isEmpty() && modifier==dragModifier &&
                   candidate=="edit:timeline:"+dragModifier && value["type"]=="none" &&
                   clipDragDirections().contains(gesture)) {
                    const auto base=resolve(bindings,fingers,contextKey(page,panel,selection),gesture,combined,source);
                    if(base["type"]=="move-clips" && legacyDragPair(bindings,fingers,candidate))
                        return {{"type",horizontalDirection(gesture)=="left"?"vertical-drag-down":"vertical-drag-up"}};
                }
                if(source)*source=candidate;
                return value;
            }
        }
        return page=="edit"?nativeDefault(gesture):QJsonObject{{"type","none"}};
    }
    static bool legacyDragPair(const QJsonObject &bindings,int fingers,const QString &held) {
        for(const auto &direction:clipDragDirections()) {
            if(explicitBinding(bindings,fingers,held,direction)["type"]!="none" ||
               explicitBinding(bindings,fingers,"edit:timeline:default",direction)["type"]!="move-clips")return false;
        }
        return true;
    }
    static void assign(QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture,const QJsonObject &value) {
        auto byFinger=bindings[group(fingers)].toObject(),byScope=byFinger[scope].toObject();
        if(value.isEmpty())byScope.remove(gesture);else byScope[gesture]=value;
        if(byScope.isEmpty())byFinger.remove(scope);else byFinger[scope]=byScope;
        if(byFinger.isEmpty())bindings.remove(group(fingers));else bindings[group(fingers)]=byFinger;
    }
    static void assignPair(QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture,const QJsonObject &value) {
        assign(bindings,fingers,scope,horizontalDirection(gesture),value);
        const auto rotation=rotationDirection(horizontalDirection(gesture));
        if(rotation!=horizontalDirection(gesture))assign(bindings,fingers,scope,rotation,value);
    }
    // One gesture across panels. An explicit "none" also blocks the built-in
    // jog and any fallback from a less specific selection or modifier.
    static void assignAcrossPanels(QJsonObject &bindings,int fingers,const QString &page,
                                   const QString &layer,const QString &gesture,bool combined,
                                   const QJsonObject &value) {
        const auto write=[&](const QString &scope,const QJsonObject &binding) {
            if(combined)assignPair(bindings,fingers,scope,gesture,binding);
            else assign(bindings,fingers,scope,gesture,binding);
        };
        const auto scopes=bindings[group(fingers)].toObject().keys();
        for(const auto &scope:scopes) {
            const auto parts=scope.split(':');
            if((parts.size()==3?parts.first():QString("edit"))!=page)continue;
            const auto context=parts.last();
            auto keys=context.split('+');
            if(selectionLayer(keys.last()))keys.removeLast();
            const auto modifier=keys.isEmpty()?QString("default"):keys.join('+');
            if(context==layer || (modifier==layer && !selectionLayer(layer.split('+').last())))
                write(scope,{});
        }
        write(contextKey(page,"any",layer),value);
    }
    static bool valid(const QJsonObject &bindings) {
        for(auto finger=bindings.begin();finger!=bindings.end();++finger) {
            if((finger.key()!="three" && finger.key()!="four") || !finger.value().isObject())return false;
            const auto byFinger=finger.value().toObject();
            for(auto scope=byFinger.begin();scope!=byFinger.end();++scope) {
                if(!validScope(scope.key()) || !scope.value().isObject())return false;
                const auto group=scope.value().toObject();
                for(auto gesture=group.begin();gesture!=group.end();++gesture) {
                    if(!gestures().contains(gesture.key()) || !gesture.value().isObject())return false;
                    const auto binding=gesture.value().toObject();const auto type=binding["type"].toString();
                    if(type=="vertical-drag") {
                        if(binding.size()!=1 || (gesture.key()!="up" && gesture.key()!="down") ||
                           !scope.key().startsWith("edit:timeline:"))return false;
                    } else if(type=="clip-drag" || !verticalDragLabel(type).isEmpty()) {
                        if(binding.size()!=1 || !clipDragDirections().contains(gesture.key()) ||
                           !scope.key().startsWith("edit:timeline:"))return false;
                    } else if(type=="none" || type=="jog" || type=="audio-level" || type=="move-clips" || type=="roll" || type=="trim-in" || type=="trim-out") {if(binding.size()!=1)return false;}
                    else if(type=="command") {
                        if(binding.size()!=4 || !binding["id"].isString() || binding["id"].toString().isEmpty() ||
                           binding["id"].toString().size()>2048 || !binding["label"].isString() || !binding["repeat"].isBool())return false;
                    } else return false;
                }
            }
        }
        return true;
    }
    static QSet<QString> commandIds(const QJsonObject &bindings) {
        QSet<QString> ids;
        for(int fingers:{3,4})for(const auto &scope:bindings[group(fingers)].toObject().keys())for(const auto &gesture:gestures()) {
            const auto binding=explicitBinding(bindings,fingers,scope,gesture);
            if(binding["type"]=="command" && !mouseDrag(binding) && binding["id"]!="clip-color.selector")ids.insert(binding["id"].toString());
        }
        return ids;
    }
    static bool hasPage(const QJsonObject &bindings,int fingers,const QString &page) {
        if(page=="edit")return true;
        for(const auto &key:bindings[group(fingers)].toObject().keys())if(key.startsWith(page+":"))return true;
        return false;
    }

};
}
