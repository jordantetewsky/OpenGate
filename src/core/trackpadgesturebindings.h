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
    static QStringList gestures(){return {"left","right","up","down","clockwise","counterclockwise"};}
    static QStringList scopes(){return {"default","audio","video","selected","shift","option","control","command"};}
    static QStringList pages(){return {"edit","cut","color","fairlight","media","fusion","deliver","photo"};}
    static QStringList panels(){return {"any","timeline","viewer","media-pool","inspector","mixer","color-wheels"};}
    static QString contextKey(const QString &page,const QString &panel,const QString &scope) {
        if(page=="edit" && panel=="any")return scope;
        return page+":"+panel+":"+scope;
    }
    static bool validLayer(const QString &key){
        if(scopes().contains(key))return true;
        const auto parts=key.split('+');const QStringList modifiers{"shift","control","option","command"};QStringList canonical;
        for(const auto &modifier:modifiers)if(parts.contains(modifier))canonical.append(modifier);
        return canonical.size()>1 && canonical.join("+")==key;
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
    static QJsonObject resolve(const QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture) {
        const auto parts=scope.split(':');
        const auto page=parts.size()==3?parts[0]:QString("edit");
        const auto panel=parts.size()==3?parts[1]:QString("any");
        const auto context=parts.size()==3?parts[2]:scope;
        QStringList candidates{contextKey(page,panel,context)};
        if(context=="audio" || context=="video")candidates.append(contextKey(page,panel,"selected"));
        candidates.append(contextKey(page,panel,"default"));
        candidates.append(contextKey(page,"any",context));
        if(context=="audio" || context=="video")candidates.append(contextKey(page,"any","selected"));
        candidates.append(contextKey(page,"any","default"));
        for(const auto &candidate:candidates) {
            const auto value=explicitBinding(bindings,fingers,candidate,gesture);
            if(!value.isEmpty())return value;
        }
        return page=="edit"?nativeDefault(gesture):QJsonObject{{"type","none"}};
    }
    static void assign(QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture,const QJsonObject &value) {
        auto byFinger=bindings[group(fingers)].toObject(),byScope=byFinger[scope].toObject();
        if(value.isEmpty())byScope.remove(gesture);else byScope[gesture]=value;
        if(byScope.isEmpty())byFinger.remove(scope);else byFinger[scope]=byScope;
        if(byFinger.isEmpty())bindings.remove(group(fingers));else bindings[group(fingers)]=byFinger;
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
                    if(type=="none" || type=="jog" || type=="audio-level" || type=="move-clips" || type=="roll" || type=="trim-in" || type=="trim-out") {if(binding.size()!=1)return false;}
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
            if(binding["type"]=="command")ids.insert(binding["id"].toString());
        }
        return ids;
    }
    static bool hasClipMove(const QJsonObject &bindings,int fingers) {
        for(const auto &scope:bindings[group(fingers)].toObject().keys())for(const auto &gesture:{QString("left"),QString("right")})
            if(explicitBinding(bindings,fingers,scope,gesture)["type"]=="move-clips")return true;
        return false;
    }
    static bool hasVertical(const QJsonObject &bindings,int fingers) {
        for(const auto &scope:bindings[group(fingers)].toObject().keys())for(const auto &gesture:{QString("up"),QString("down")})
            if(resolve(bindings,fingers,scope,gesture)["type"]!="none")return true;
        return false;
    }
    static bool hasPage(const QJsonObject &bindings,int fingers,const QString &page) {
        if(page=="edit")return true;
        for(const auto &key:bindings[group(fingers)].toObject().keys())if(key.startsWith(page+":"))return true;
        return false;
    }
    static bool hasSelectionContext(const QJsonObject &bindings,int fingers) {
        const auto entry=bindings[group(fingers)].toObject();
        for(const auto &scope:entry.keys())if(scope=="audio" || scope=="video" || scope.endsWith(":audio") || scope.endsWith(":video") || scope=="selected" || scope.endsWith(":selected"))return true;
        return false;
    }
};
}
