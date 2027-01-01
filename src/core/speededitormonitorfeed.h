// SPDX-License-Identifier: MIT
#pragma once
#include <QJsonObject>
#include <QStringList>
#include <QPointer>
#include <functional>
#include <atomic>
#include "speededitorprecision.h"

namespace Unbound {
// GUI-thread bridge. The runtime supplies a snapshot on demand so a hidden
// monitor never asks the profile store to format a single mapping.
class SpeedEditorMonitorFeed {
public:
    struct Frame {
        QString key,gesture,mode,command,result,context;
        QStringList held;
        int steps=0;
    };
    using Profile=std::function<QJsonObject()>;
    using Observer=std::function<void(const Frame &)>;
    using Availability=std::function<QString(const QString &)>;
    static void bind(QObject *owner,Profile getter,std::function<void(bool)> visibility={},Availability availability={},
                     SpeedEditorPrecision *precision=nullptr) {
        auto &s=state();
        s.owner=owner;
        s.profile=std::move(getter);
        s.visibility=std::move(visibility);
        s.availability=std::move(availability);
        s.precision=precision;
        if(observed() && s.visibility)s.visibility(true);
        changed();
    }
    static void subscribe(Observer observer,std::function<void()> refresh={}) {
        state().observe=std::move(observer);
        state().refresh=std::move(refresh);
        const bool visible=bool(state().observe);
        if(enabled().exchange(visible,std::memory_order_relaxed)!=visible &&
           state().owner && state().visibility)state().visibility(visible);
        changed();
    }
    static bool observed() {return enabled().load(std::memory_order_relaxed);}
    static SpeedEditorPrecision *precision() {return state().precision;}
    static void changed() {if(state().refresh)state().refresh();}
    static QJsonObject profile() {
        auto &s=state();
        return s.owner && s.profile?s.profile():QJsonObject{};
    }
    static void publish(const Frame &frame) {if(state().observe)state().observe(frame);}
    static QString unavailable(const QString &key) {
        auto &s=state();
        return s.owner && s.availability?s.availability(key):QString{};
    }
private:
    struct State {
        QPointer<QObject> owner;
        Profile profile;
        Availability availability;
        QPointer<SpeedEditorPrecision> precision;
        Observer observe;
        std::function<void()> refresh;
        std::function<void(bool)> visibility;
    };
    static State &state() {static State value;return value;}
    static std::atomic<bool> &enabled() {static std::atomic<bool> value{false};return value;}
};
}
