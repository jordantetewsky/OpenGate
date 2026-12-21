// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QKeySequence>
#include <QJsonParseError>

namespace Unbound {
// Owns only OpenGate's double-tap layer, keyed by the exact native keyboard
// preset name. Resolve's original preset files and native single keys are read-only.
class KeyboardDoubleTapProfiles {
public:
    explicit KeyboardDoubleTapProfiles(QString path=settingsProfilePath("KeyboardDoubleTap.json")):path(std::move(path)) {
        QFile file(this->path);if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly) || file.size()>4*1024*1024){failure="Double Tap profiles could not be read.";return;}
        QJsonParseError parse;
        const auto doc=QJsonDocument::fromJson(file.readAll(),&parse);
        if(parse.error!=QJsonParseError::NoError || !doc.isObject() || doc.object()["version"].toInt()!=1 || !doc.object()["presets"].isObject()) {
            failure="Double Tap profiles have an unsupported format.";return;
        }
        const auto candidate=doc.object()["presets"].toObject();
        for(auto it=candidate.begin();it!=candidate.end();++it) {
            if(it.key().isEmpty() || it.key().size()>512 || !it.value().isObject()){failure="Invalid keyboard preset.";return;}
            const auto entries=it.value().toObject();
            for(auto entry=entries.begin();entry!=entries.end();++entry)if(!validKey(entry.key()) || !validBinding(entry.value().toObject())) {
                failure="Invalid Double Tap assignment.";return;
            }
        }
        const auto timing=doc.object().value("timingMs");
        if(!timing.isUndefined() && !timing.isObject()){failure="Invalid Double Tap timing.";return;}
        const auto savedTiming=timing.toObject();
        for(auto it=savedTiming.begin();it!=savedTiming.end();++it) {
            if(it.key().isEmpty() || it.key().size()>512 || !it.value().isDouble() ||
                it.value().toDouble()!=it.value().toInt() || !validInterval(it.value().toInt())) {
                failure="Invalid Double Tap timing.";return;
            }
        }
        const auto savedKeys=doc.object().value("keyTimingMs");
        if(!savedKeys.isUndefined() && !savedKeys.isObject()){failure="Invalid Double Tap key timing.";return;}
        const auto keyTiming=savedKeys.toObject();
        for(auto preset=keyTiming.begin();preset!=keyTiming.end();++preset){
            if(!preset.value().isObject()){failure="Invalid Double Tap key timing.";return;}
            const auto keys=preset.value().toObject(),entries=candidate[preset.key()].toObject();
            for(auto key=keys.begin();key!=keys.end();++key)if(!entries.contains(key.key()) || !validTimingValue(key.value())){
                failure="Invalid Double Tap key timing.";return;
            }
        }
        presets=candidate;timingMs=savedTiming;keyTimingMs=keyTiming;
        // Existing assignments retain the effective delay they had before
        // per-key timing was introduced, even if the profile default changes.
        for(auto preset=presets.begin();preset!=presets.end();++preset)
            keyTimingMs[preset.key()]=effectiveKeyTimings(preset.key(),preset.value().toObject(),intervalMs(preset.key()),keyTimingMs[preset.key()].toObject());
    }
    static constexpr int defaultIntervalMs=120;
    static constexpr int minIntervalMs=80;
    static constexpr int maxIntervalMs=350;
    QString error() const{return failure;}
    int intervalMs(const QString &preset) const{return timingMs[preset].toInt(defaultIntervalMs);}
    QString setIntervalMs(const QString &preset,int milliseconds) {
        if(!validInterval(milliseconds))return "Invalid Double Tap interval.";
        auto next=timingMs;
        if(milliseconds==defaultIntervalMs)next.remove(preset);else next[preset]=milliseconds;
        return persist(preset,presets,next,keyTimingMs);
    }
    QJsonObject assignments(const QString &preset) const{return presets[preset].toObject();}
    QJsonObject keyIntervals(const QString &preset) const{return keyTimingMs[preset].toObject();}
    int keyIntervalMs(const QString &preset,const QString &key) const{return keyIntervals(preset)[key].toInt(intervalMs(preset));}
    static QString validateLayer(const QJsonObject &entries,int interval,const QJsonObject &keyIntervals) {
        if(!validInterval(interval))return "Invalid Double Tap interval.";
        for(auto it=entries.begin();it!=entries.end();++it)
            if(!validKey(it.key()) || !validBinding(it.value().toObject()))return "Invalid Double Tap assignment.";
        for(auto it=keyIntervals.begin();it!=keyIntervals.end();++it)
            if(!entries.contains(it.key()) || !validTimingValue(it.value()))return "Invalid Double Tap key timing.";
        return {};
    }
    QString replace(const QString &preset,const QJsonObject &entries,int interval,const QJsonObject &keyIntervals) {
        const auto error=validateLayer(entries,interval,keyIntervals);if(!error.isEmpty())return error;
        auto next=presets,timing=timingMs,keys=keyTimingMs;
        if(entries.isEmpty())next.remove(preset);else next[preset]=entries;
        if(interval==defaultIntervalMs)timing.remove(preset);else timing[preset]=interval;
        if(entries.isEmpty())keys.remove(preset);else keys[preset]=effectiveKeyTimings(preset,entries,interval,keyIntervals);
        return persist(preset,next,timing,keys);
    }
    QString assign(const QString &preset,const QKeySequence &key,const QString &command,const QString &label) {
        const auto encoded=key.toString(QKeySequence::PortableText);
        if(!validKey(encoded) || !validBinding({{"command",command},{"label",label}}))return "Invalid Double Tap key or command.";
        auto next=assignments(preset);next[encoded]=QJsonObject{{"command",command},{"label",label}};
        return write(preset,next);
    }
    QString remove(const QString &preset,const QKeySequence &key) {
        auto next=assignments(preset);next.remove(key.toString(QKeySequence::PortableText));return write(preset,next);
    }
    QString clear(const QString &preset){return write(preset,{});}
private:
    QString path,failure;
    QJsonObject presets,timingMs,keyTimingMs;
    static bool validInterval(int value){return value>=minIntervalMs && value<=maxIntervalMs;}
    static bool validTimingValue(const QJsonValue &value){return value.isDouble() && value.toDouble()==value.toInt() && validInterval(value.toInt());}
    QJsonObject effectiveKeyTimings(const QString &preset,const QJsonObject &entries,int defaultInterval,const QJsonObject &provided) const {
        const auto existing=keyIntervals(preset);QJsonObject result;
        for(auto it=entries.begin();it!=entries.end();++it)result[it.key()]=provided.value(it.key()).toInt(existing.value(it.key()).toInt(defaultInterval));
        return result;
    }
    static bool validKey(const QString &text) {
        const auto key=QKeySequence::fromString(text,QKeySequence::PortableText);
        return !key.isEmpty() && key.count()==1 && key.toString(QKeySequence::PortableText)==text;
    }
    static bool validBinding(const QJsonObject &value) {
        return value.size()==2 && value["command"].isString() && !value["command"].toString().isEmpty() &&
            value["command"].toString().size()<=2048 && value["label"].isString();
    }
    QString write(const QString &preset,const QJsonObject &entries) {
        auto keyTimings=keyIntervals(preset);
        for(const auto &key:keyTimings.keys())if(!entries.contains(key))keyTimings.remove(key);
        return replace(preset,entries,intervalMs(preset),keyTimings);
    }
    QString persist(const QString &preset,const QJsonObject &next,const QJsonObject &timing,const QJsonObject &keys) {
        if(!failure.isEmpty())return failure;
        if(preset.isEmpty() || preset.size()>512)return "Select a saved native keyboard preset first.";
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) || !AtomicJsonFile::write(path,{{"version",1},{"presets",next},{"timingMs",timing},{"keyTimingMs",keys}}))return "Could not save Double Tap settings.";
        presets=next;timingMs=timing;keyTimingMs=keys;return {};
    }
};
}
