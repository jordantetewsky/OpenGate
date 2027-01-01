// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorcontrols.h"
#include <QJsonObject>
#include <QSet>

namespace Unbound {
// The hardware report carries up to six simultaneous keys. Chords are
// identified by their members, independent of physical press order.
struct SpeedEditorChords {
    static constexpr int limit=6;
    static constexpr double window=.100;
    static QString nativePair(){return "in+out";}
    static bool eligible(const QString &key) {
        return key!="dial" && !speedEditorNativeMode(key) && speedEditorControlIds().contains(key);
    }
    static QString id(QStringList keys) {
        keys.sort();
        return keys.join('+');
    }
    static QString label(const QString &id) {
        QStringList names;
        for(const auto &key:id.split('+'))names.append(speedEditorControlName(key));
        return names.join(" + ");
    }
    static bool valid(const QString &name) {
        const auto keys=name.split('+');
        if(keys.size()<2 || keys.size()>limit || id(keys)!=name)return false;
        QSet<QString> unique;
        for(const auto &key:keys) {
            if(!eligible(key) || unique.contains(key))return false;
            unique.insert(key);
        }
        return true;
    }
    static QJsonObject bindings(const QJsonObject &profile) {
        return profile["chords"].toObject();
    }
    static QJsonObject display(const QJsonObject &profile) {
        auto result=bindings(profile);
        if(!result.contains(nativePair()))result[nativePair()]=QJsonObject{{"native",true}};
        return result;
    }
    static QString command(const QJsonObject &binding) {
        return binding["native"].toBool()?QString("markResetInOut"):binding["command"].toString();
    }
};
}
