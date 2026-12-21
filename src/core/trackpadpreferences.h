// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadphysics.h"
#include "trackpadgesturebindings.h"
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <functional>

namespace Unbound {
// Single persistent owner of trackpad enablement and gesture tuning.
class TrackpadPreferences {
public:
    struct Value {bool enabled=false;bool flickEnabled=false;TrackpadPhysics::Settings motion;QJsonObject bindings;};
    explicit TrackpadPreferences(QString path=settingsProfilePath("TrackpadPhysics.json")):path(std::move(path)) {
        QFile file(this->path);
        if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly)){failure="Trackpad preferences could not be read.";return;}
        QJsonParseError error;
        const auto document=QJsonDocument::fromJson(file.readAll(),&error);
        if(error.error!=QJsonParseError::NoError || !document.isObject() || document.object()["version"].toInt()!=1) {
            failure="Trackpad preferences have an unsupported format.";return;
        }
        const auto data=document.object();
        current.enabled=data["enabled"].toBool();
        current.flickEnabled=data["flickEnabled"].toBool(false);
        current.motion.three=mode(data["three"],current.motion.three);
        current.motion.four=mode(data["four"],current.motion.four);
        current.motion.linearSensitivity=std::clamp(data["linear"].toDouble(180),20.0,600.0);
        current.motion.circularSensitivity=std::clamp(data["circular"].toDouble(18),2.0,100.0);
        current.motion.flickHalfLife=std::clamp(data["flick"].toDouble(0.18),0.0,0.8);
        current.motion.invert=data["invert"].toBool();
        current.motion.precisionGain=std::clamp(data["precision"].toDouble(0.35),0.1,1.0);
        if(data.contains("bindings") && (!data["bindings"].isObject() || !TrackpadGestureBindings::valid(data["bindings"].toObject()))) {
            current.enabled=false;failure="Trackpad gesture assignments could not be read.";return;
        }
        current.bindings=data["bindings"].toObject();
    }
    Value value() const {return current;}
    QString error() const {return failure;}
    std::function<void(Value)> changed;
    QString save(Value next) {
        if(!failure.isEmpty())return failure;
        if(!TrackpadGestureBindings::valid(next.bindings))return "Invalid trackpad gesture assignment.";
        const QJsonObject data{{"version",1},{"enabled",next.enabled},{"flickEnabled",next.flickEnabled},{"three",int(next.motion.three)},
            {"four",int(next.motion.four)},{"linear",next.motion.linearSensitivity},
            {"circular",next.motion.circularSensitivity},{"flick",next.motion.flickHalfLife},{"invert",next.motion.invert},{"precision",next.motion.precisionGain},{"bindings",next.bindings}};
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) || !AtomicJsonFile::write(path,data))
            return "Trackpad preferences could not be saved.";
        current=next;if(changed)changed(current);return {};
    }
private:
    QString path,failure;
    Value current;
    static TrackpadPhysics::Mode mode(QJsonValue value,TrackpadPhysics::Mode fallback) {
        const auto number=value.toInt(int(fallback));
        return number>=0 && number<=3?static_cast<TrackpadPhysics::Mode>(number):fallback;
    }
};
}
