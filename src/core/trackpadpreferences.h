// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadphysics.h"
#include "timelineclipfollow.h"
#include "trackpadgesturebindings.h"
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QJsonArray>
#include <QJsonParseError>
#include <QUuid>
#include <functional>

namespace Unbound {
// Sole owner of global Trackpad preferences and independently selectable motion
// profiles. Older per-profile preferences migrate from the active profile.
class TrackpadPreferences {
public:
    struct Value {
        bool enabled=false, flickEnabled=true, pinchZoom=true, hapticFrames=false;
        ClipMoveFollow clipMoveFollow=ClipMoveFollow::PageJump;
        TrackpadPhysics::Settings motion;
        QJsonObject bindings;
        int verticalDragKey=Qt::Key_Shift;
    };
    explicit TrackpadPreferences(QString path=settingsProfilePath("TrackpadPhysics.json")):path(std::move(path)) {
        profiles.append(profile("default","Default",{}));active="default";
        QFile file(this->path);if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly) || file.size()>8*1024*1024){failure="Trackpad preferences could not be read.";return;}
        QJsonParseError error;const auto doc=QJsonDocument::fromJson(file.readAll(),&error);
        if(error.error!=QJsonParseError::NoError || !doc.isObject()){failure="Trackpad preferences have an unsupported format.";return;}
        const auto data=doc.object();const auto version=data["version"].toInt();
        if(version==1) {
            if(!decode(data,current)){failure="Trackpad gesture assignments could not be read.";current={};return;}
            profiles.replace(0,profile(active,"Default",current));return;
        }
        if(version!=2 || !data["profiles"].isArray() || !data["active"].isString()) {failure="Trackpad preferences have an unsupported format.";return;}
        const auto entries=data["profiles"].toArray();QSet<QString> ids,names;bool found=false;Value loaded;
        if(entries.isEmpty() || entries.size()>256){failure="Trackpad profile list is invalid.";return;}
        for(const auto &entry:entries) {
            const auto row=entry.toObject();const auto id=row["id"].toString(),name=row["name"].toString();Value value;
            if(id.isEmpty() || name.trimmed().isEmpty() || ids.contains(id) || names.contains(name.toCaseFolded()) || !row["settings"].isObject() || !decode(row["settings"].toObject(),value)) {
                failure="Trackpad profile could not be read.";return;
            }
            ids.insert(id);names.insert(name.toCaseFolded());
            if(id==data["active"].toString()){loaded=value;found=true;}
        }
        if(!found){failure="Active Trackpad profile is unavailable.";return;}
        profiles=entries;active=data["active"].toString();current=loaded;current.enabled=data["enabled"].toBool();
        if(data["global"].isObject())decodeGlobal(data["global"].toObject(),current);
    }
    Value value() const {return current;}
    QString error() const {return failure;}
    QString activeId() const{return active;}
    QString activeName() const{const auto index=find(active);return index<0?QString():profiles[index].toObject()["name"].toString();}
    QJsonArray list() const{return profiles;}
    std::function<void(Value)> changed;
    std::function<void()> selectionChanged;
    QString save(Value next) {
        if(!TrackpadGestureBindings::valid(next.bindings))return "Invalid trackpad gesture assignment.";
        auto entries=profiles;const int index=find(active);
        if(index<0)return "Active Trackpad profile is unavailable.";
        entries.replace(index,profile(active,entries[index].toObject()["name"].toString(),next));
        return commit(entries,active,next);
    }
    QString saveGlobal(Value next) {
        auto committed=current;copyGlobal(next,committed);return commit(profiles,active,committed);
    }
    static void copyGlobal(const Value &from,Value &to) {
        to.enabled=from.enabled;to.flickEnabled=from.flickEnabled;to.pinchZoom=from.pinchZoom;
        to.hapticFrames=from.hapticFrames;to.clipMoveFollow=from.clipMoveFollow;
    }
    QString select(const QString &id) {
        const auto index=find(id);if(index<0)return "Trackpad profile no longer exists.";
        Value next;if(!decode(profiles[index].toObject()["settings"].toObject(),next))return "Invalid Trackpad profile.";
        copyGlobal(current,next);return commit(profiles,id,next);
    }
    QString create(QString name,bool duplicate) {
        return insert(std::move(name),duplicate?current:Value{});
    }
    QString createFrom(QString name,Value value){if(!TrackpadGestureBindings::valid(value.bindings))return "Invalid trackpad gesture assignment.";return insert(std::move(name),value);}
    QString exportProfile(const QString &destination) const {
        const int index=find(active);if(index<0)return "Active Trackpad profile is unavailable.";
        auto saved=profiles[index].toObject();saved.remove("id");
        auto settings=saved["settings"].toObject();
        for(const auto &key:encodeGlobal(current).keys())settings.remove(key);
        saved["settings"]=settings;
        return AtomicJsonFile::write(destination,{{"format","opengate-trackpad-profile"},{"version",1},{"profile",saved}})?QString():QString("Could not export Trackpad profile.");
    }
    QString importProfile(const QString &source) {
        QFile file(source);if(!file.open(QIODevice::ReadOnly) || file.size()>4*1024*1024)return "Trackpad profile could not be read.";
        QJsonParseError parse;const auto document=QJsonDocument::fromJson(file.readAll(),&parse);const auto root=document.object();
        const auto saved=root["profile"].toObject();Value imported;
        if(parse.error!=QJsonParseError::NoError || root["format"]!="opengate-trackpad-profile" || root["version"].toInt()!=1 ||
           !saved["name"].isString() || !saved["settings"].isObject() || !decode(saved["settings"].toObject(),imported))return "Invalid Trackpad profile.";
        const auto original=saved["name"].toString().trimmed();if(original.isEmpty() || original.size()>100)return "Invalid Trackpad profile name.";
        auto name=original;
        for(int suffix=1;!validName(name).isEmpty() && suffix<=256;++suffix)
            name=original.left(82)+QString(" (imported %1)").arg(suffix);
        return insert(name,imported);
    }
    QString rename(QString name) {
        name=name.trimmed();const auto error=validName(name,active);if(!error.isEmpty())return error;
        const auto index=find(active);if(index<0)return "Trackpad profile no longer exists.";
        auto entries=profiles;entries.replace(index,profile(active,name,current));return commit(entries,active,current);
    }
    QString remove() {
        if(profiles.size()<=1)return "Keep at least one Trackpad profile.";
        const auto index=find(active);if(index<0)return "Trackpad profile no longer exists.";
        auto entries=profiles;entries.removeAt(index);const auto row=entries.first().toObject();
        Value next;if(!decode(row["settings"].toObject(),next))return "Invalid Trackpad profile.";
        copyGlobal(current,next);return commit(entries,row["id"].toString(),next);
    }
private:
    QString path,failure,active;
    QJsonArray profiles;
    Value current;
    QString insert(QString name,Value next) {
        name=name.trimmed();const auto error=validName(name);if(!error.isEmpty())return error;
        if(profiles.size()>=256)return "Too many Trackpad profiles.";
        const auto id=QUuid::createUuid().toString(QUuid::WithoutBraces);copyGlobal(current,next);
        auto entries=profiles;entries.append(profile(id,name,next));return commit(entries,id,next);
    }
    int find(const QString &id) const {
        for(int i=0;i<profiles.size();++i)if(profiles[i].toObject()["id"].toString()==id)return i;
        return -1;
    }
    QString validName(const QString &name,const QString &except={}) const {
        if(name.isEmpty() || name.size()>100)return "Enter a Trackpad profile name.";
        for(const auto &entry:profiles)if(entry.toObject()["id"].toString()!=except && entry.toObject()["name"].toString().compare(name,Qt::CaseInsensitive)==0)
            return "A Trackpad profile already uses that name.";
        return {};
    }
    QString commit(const QJsonArray &entries,const QString &id,Value next) {
        if(!failure.isEmpty())return failure;
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) || !AtomicJsonFile::write(path,{{"version",2},{"enabled",next.enabled},{"active",id},{"profiles",entries},{"global",encodeGlobal(next)}}))
            return "Trackpad preferences could not be saved.";
        const auto oldNames=profileNames(profiles);const auto oldId=active;
        profiles=entries;active=id;current=next;if(changed)changed(current);
        if(selectionChanged && (oldId!=active || oldNames!=profileNames(profiles)))selectionChanged();return {};
    }
    static QStringList profileNames(const QJsonArray &entries) {
        QStringList names;for(const auto &entry:entries){const auto row=entry.toObject();names.append(row["id"].toString());names.append(row["name"].toString());}return names;
    }
    static QJsonObject profile(const QString &id,const QString &name,const Value &value) {
        const QJsonObject settings{{"gestureModesVersion",1},{"three",int(value.motion.three==TrackpadPhysics::Mode::Combined?TrackpadPhysics::Mode::Automatic:value.motion.three)},{"four",int(value.motion.four==TrackpadPhysics::Mode::Combined?TrackpadPhysics::Mode::Automatic:value.motion.four)},
            {"combinedThree",value.motion.three==TrackpadPhysics::Mode::Combined},{"combinedFour",value.motion.four==TrackpadPhysics::Mode::Combined},
            {"linear",value.motion.linearSensitivity},{"circular",value.motion.circularSensitivity},{"flick",value.motion.flickHalfLife},
            {"invert",value.motion.invert},{"precision",value.motion.precisionGain},{"bindings",value.bindings},
            {"verticalDragKey",value.verticalDragKey}};
        return {{"id",id},{"name",name},{"settings",settings}};
    }
    static QJsonObject encodeGlobal(const Value &v) {
        return {{"flickEnabled",v.flickEnabled},{"pinchZoom",v.pinchZoom},{"hapticFrames",v.hapticFrames},{"clipMoveFollow",int(v.clipMoveFollow)}};
    }
    static void decodeGlobal(const QJsonObject &data,Value &value) {
        value.flickEnabled=data["flickEnabled"].toBool(value.flickEnabled);value.pinchZoom=data["pinchZoom"].toBool(true);value.hapticFrames=data["hapticFrames"].toBool(false);
        value.clipMoveFollow=ClipMoveFollow(std::clamp(data["clipMoveFollow"].toInt(int(ClipMoveFollow::PageJump)),0,2));
    }
    static bool decode(const QJsonObject &data,Value &value) {
        value.enabled=data["enabled"].toBool();decodeGlobal(data,value);
        value.motion.three=mode(data["three"],value.motion.three);value.motion.four=mode(data["four"],value.motion.four);
        value.motion.linearSensitivity=std::clamp(data["linear"].toDouble(180),20.0,600.0);
        value.motion.circularSensitivity=std::clamp(data["circular"].toDouble(18),2.0,100.0);
        value.motion.flickHalfLife=std::clamp(data["flick"].toDouble(0.18),0.0,0.8);
        value.motion.invert=data["invert"].toBool();value.motion.precisionGain=std::clamp(data["precision"].toDouble(0.35),0.1,1.0);
        if(data.contains("bindings") && (!data["bindings"].isObject() || !TrackpadGestureBindings::valid(data["bindings"].toObject())))return false;
        value.bindings=data["bindings"].toObject();
        value.verticalDragKey=data["verticalDragKey"].toInt(Qt::Key_Shift);
        if(value.verticalDragKey<=0 || value.verticalDragKey>=Qt::Key_unknown ||
           value.verticalDragKey==Qt::Key_Escape)return false;
        if(data["combinedThree"].toBool())value.motion.three=TrackpadPhysics::Mode::Combined;
        if(data["combinedFour"].toBool())value.motion.four=TrackpadPhysics::Mode::Combined;
        if(!data.contains("gestureModesVersion")) {
            if(value.motion.three==TrackpadPhysics::Mode::Automatic && !TrackpadGestureBindings::hasDistinctPairs(value.bindings,3))value.motion.three=TrackpadPhysics::Mode::Combined;
            if(value.motion.four==TrackpadPhysics::Mode::Automatic && !TrackpadGestureBindings::hasDistinctPairs(value.bindings,4))value.motion.four=TrackpadPhysics::Mode::Combined;
        }
        return true;
    }
    static TrackpadPhysics::Mode mode(QJsonValue value,TrackpadPhysics::Mode fallback) {
        const auto number=value.toInt(int(fallback));return number>=0 && number<=4?static_cast<TrackpadPhysics::Mode>(number):fallback;
    }
};
}
