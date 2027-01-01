// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorchords.h"

namespace Unbound {
// Buffer only possible chord members. The caller replays unmatched presses
// into the normal gesture session with their original timestamps.
class SpeedEditorChordInput {
public:
    struct Edge {QString key;double time;};
    struct Result {
        QList<Edge> replay;
        QString command;
        bool consumed=false;
    };
    bool idle() const {return pending.isEmpty() && owned.isEmpty();}
    QStringList buttons() const {
        auto keys=owned.values();
        for(const auto &edge:pending)keys.append(edge.key);
        return keys;
    }
    Result press(const QJsonObject &bindings,const QString &key,double time) {
        if(owned.contains(key))return {{},{},true};
        for(const auto &edge:pending)if(edge.key==key)return {{},{},true};
        Result result;
        auto proposed=buttons();
        proposed.append(key);
        if(!owned.isEmpty() || !matches(bindings,proposed)) {
            result=resolve(bindings);
            if(!owned.isEmpty() || !matches(bindings,{key}))return result;
        }
        pending.append({key,time});
        result.consumed=true;
        QStringList keys;
        for(const auto &edge:pending)keys.append(edge.key);
        if(bindings.contains(SpeedEditorChords::id(keys)) && !matches(bindings,keys,true)) {
            auto complete=resolve(bindings);
            result.command=complete.command;
        }
        return result;
    }
    Result release(const QJsonObject &bindings,const QString &key) {
        Result result;
        for(const auto &edge:pending)if(edge.key==key){result=resolve(bindings);break;}
        result.consumed=owned.remove(key);
        return result;
    }
    Result tick(const QJsonObject &bindings,double time) {
        if(!pending.isEmpty() && time-pending.first().time>=SpeedEditorChords::window)return resolve(bindings);
        return {};
    }
    Result resolve(const QJsonObject &bindings) {
        Result result;
        if(pending.isEmpty())return result;
        QStringList keys;
        for(const auto &edge:pending)keys.append(edge.key);
        const auto chord=bindings.value(SpeedEditorChords::id(keys)).toObject();
        if(chord.isEmpty())result.replay=pending;
        else {
            result.command=SpeedEditorChords::command(chord);
            for(const auto &key:keys)owned.insert(key);
        }
        pending.clear();
        return result;
    }
private:
    QList<Edge> pending;
    QSet<QString> owned;
    static bool matches(const QJsonObject &bindings,const QStringList &keys,bool longer=false) {
        for(auto it=bindings.begin();it!=bindings.end();++it) {
            const auto members=it.key().split('+');
            if(longer && members.size()<=keys.size())continue;
            if(std::all_of(keys.begin(),keys.end(),[&](const QString &key){return members.contains(key);}))return true;
        }
        return false;
    }
};
}
