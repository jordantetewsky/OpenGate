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
    static QStringList scopes(){return {"default","audio","video","shift","option","control","command"};}
    static QString group(int fingers){return fingers==4?QStringLiteral("four"):QStringLiteral("three");}
    static QJsonObject nativeDefault(const QString &gesture) {
        return {{"type",gesture=="up" || gesture=="down"?"none":"jog"}};
    }
    static QJsonObject explicitBinding(const QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture) {
        return bindings[group(fingers)].toObject()[scope].toObject()[gesture].toObject();
    }
    static QJsonObject resolve(const QJsonObject &bindings,int fingers,const QString &scope,const QString &gesture) {
        auto selected=explicitBinding(bindings,fingers,scope,gesture);
        if(selected.isEmpty() && scope!="default")selected=explicitBinding(bindings,fingers,"default",gesture);
        return selected.isEmpty()?nativeDefault(gesture):selected;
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
                if(!scopes().contains(scope.key()) || !scope.value().isObject())return false;
                const auto group=scope.value().toObject();
                for(auto gesture=group.begin();gesture!=group.end();++gesture) {
                    if(!gestures().contains(gesture.key()) || !gesture.value().isObject())return false;
                    const auto binding=gesture.value().toObject();const auto type=binding["type"].toString();
                    if(type=="none" || type=="jog") {if(binding.size()!=1)return false;}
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
        for(int fingers:{3,4})for(const auto &scope:scopes())for(const auto &gesture:gestures()) {
            const auto binding=explicitBinding(bindings,fingers,scope,gesture);
            if(binding["type"]=="command")ids.insert(binding["id"].toString());
        }
        return ids;
    }
    static bool hasVertical(const QJsonObject &bindings,int fingers) {
        for(const auto &scope:scopes())for(const auto &gesture:{QString("up"),QString("down")})
            if(resolve(bindings,fingers,scope,gesture)["type"]!="none")return true;
        return false;
    }
    static bool hasSelectionContext(const QJsonObject &bindings,int fingers) {
        const auto entry=bindings[group(fingers)].toObject();return entry.contains("audio") || entry.contains("video");
    }
};
}
