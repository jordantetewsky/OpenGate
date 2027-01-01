// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include "speededitorprofileedits.h"
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QJsonParseError>
#include <QLockFile>
#include <QSet>
#include <QUuid>
#include <functional>

namespace Unbound {
// Sole owner of device profiles, active selection and recoverable editing drafts.
// Independent of workspace snapshots and native keyboard presets; never dispatches.
class SpeedEditorProfiles {
public:
    explicit SpeedEditorProfiles(QString file=qEnvironmentVariable("OPENGATE_SPEED_EDITOR_PROFILES_FILE",
        settingsProfilePath("SpeedEditorProfiles.json"))):path(std::move(file)) {
        state=empty();
        if(!QFile::exists(path))return;
        failure=read(path,original);
        if(failure.isEmpty())failure=decode(original,state);
    }
    // Published only after a successful committed profile/selection change.
    // Draft edits never notify runtime consumers; this remains the sole writer.
    std::function<void(const QJsonObject &)> committedProfileChanged;
    std::function<void()> selectionChanged;
    QString precisionPath() const {return path+".precision.json";}
    QJsonObject committedProfile() const {return saved(activeId());}
    QString error() const {return failure;}
    QString activeId() const {return state["active"].toString();}
    QJsonArray list() const {
        QJsonArray result{SpeedEditorProfile::native()};
        for(const auto &entry:state["profiles"].toArray())result.append(entry);
        return result;
    }
    QJsonObject saved(const QString &id) const {
        if(id==SpeedEditorProfile::nativeId())return SpeedEditorProfile::native();
        for(const auto &entry:state["profiles"].toArray())if(entry.toObject()["id"]==id)return entry.toObject();
        return {};
    }
    QJsonObject current() const {
        auto profile=saved(activeId());
        const auto drafts=state["drafts"].toObject();
        if(drafts.contains(activeId())) {
            const auto draft=drafts[activeId()].toObject();
            if(draft.contains("controls")) {
                profile["controls"]=draft["controls"];
                if(draft["chords"].toObject().isEmpty())profile.remove("chords");
                else profile["chords"]=draft["chords"];
            } else profile["controls"]=draft;
        }
        return profile;
    }
    bool dirty() const {return state["drafts"].toObject().contains(activeId());}
    bool writable() const {return failure.isEmpty() && activeId()!=SpeedEditorProfile::nativeId();}
    QString select(const QString &id) {
        if(saved(id).isEmpty())return "Device profile no longer exists.";
        auto next=state;next["active"]=id;return commit(next);
    }
    QString create(const QString &name,bool duplicate=false) {
        const auto problem=validName(name);if(!problem.isEmpty())return problem;
        auto profile=duplicate?current():SpeedEditorProfile::native();
        profile["id"]=QUuid::createUuid().toString(QUuid::WithoutBraces);profile["name"]=name.trimmed();
        return append(profile,duplicate);
    }
    QString rename(const QString &name) {
        if(!writable())return protectedError();
        const auto problem=validName(name,activeId());if(!problem.isEmpty())return problem;
        auto next=state;auto entries=next["profiles"].toArray();
        for(int i=0;i<entries.size();++i)if(entries[i].toObject()["id"]==activeId()) {
            auto entry=entries[i].toObject();entry["name"]=name.trimmed();entries[i]=entry;
        }
        next["profiles"]=entries;return commit(next);
    }
    QString remove() {
        if(!writable())return protectedError();
        auto next=state;auto entries=next["profiles"].toArray();
        for(int i=0;i<entries.size();++i)if(entries[i].toObject()["id"]==activeId()){entries.removeAt(i);break;}
        auto drafts=next["drafts"].toObject();drafts.remove(activeId());
        next["profiles"]=entries;next["drafts"]=drafts;next["active"]=SpeedEditorProfile::nativeId();return commit(next);
    }
    QString edit(const QJsonObject &controls) {
        if(!writable())return protectedError();
        const auto problem=SpeedEditorProfile::validateControls(controls);if(!problem.isEmpty())return problem;
        return draft(controls,SpeedEditorChords::bindings(current()));
    }
    QString assignChord(const QString &id,const QString &command) {
        if(!writable())return protectedError();
        if(!SpeedEditorChords::valid(id))return "Choose two to six Speed Editor buttons.";
        auto chords=SpeedEditorChords::bindings(current());
        if(command.isEmpty())chords.remove(id);
        else chords[id]=QJsonObject{{"command",command}};
        return draft(current()["controls"].toObject(),chords);
    }
    QString resetKey(const QString &key) {
        if(!speedEditorControlIds().contains(key))return "Unknown Speed Editor control.";
        auto controls=current()["controls"].toObject();controls.remove(key);return edit(controls);
    }
    QString setBehavior(const QString &key,const QString &behavior) {
        if(!writable())return protectedError();
        if(!speedEditorControlIds().contains(key) || (behavior!="actions" && behavior!="mode" && behavior!="modifier") ||
           (key=="dial" && behavior!="mode"))return "Invalid Speed Editor behavior.";
        return edit(SpeedEditorProfileEdits::behavior(current()["controls"].toObject(),key,behavior));
    }
    QString assign(const QString &key,const QString &gesture,const QJsonObject &assignment,const QString &modifier={},const QString &context={}) {
        auto controls=current()["controls"].toObject();auto control=controls[key].toObject();
        const auto behavior=control["behavior"].toString(SpeedEditorProfile::defaultBehavior(key));
        if(!speedEditorControlIds().contains(key) || !SpeedEditorProfile::gestures(behavior).contains(gesture))
            return "Invalid Speed Editor control or gesture.";
        if(!modifier.isEmpty() && (modifier==key || modifier=="dial" || !speedEditorControlIds().contains(modifier)))
            return "Invalid modifier key.";
        if(!context.isEmpty() && !SpeedEditorProfile::validContext(context))return "Invalid native assignment context.";
        return edit(SpeedEditorProfileEdits::assign(controls,key,gesture,assignment,modifier,context));
    }
    QString save() {
        if(!writable())return protectedError();
        auto next=state;auto entries=next["profiles"].toArray();
        for(int i=0;i<entries.size();++i)if(entries[i].toObject()["id"]==activeId())entries[i]=current();
        auto drafts=next["drafts"].toObject();drafts.remove(activeId());
        next["profiles"]=entries;next["drafts"]=drafts;return commit(next);
    }
    QString discard() {
        if(!writable())return protectedError();
        auto next=state;auto drafts=next["drafts"].toObject();drafts.remove(activeId());next["drafts"]=drafts;return commit(next);
    }
    QString exportProfile(const QString &destination) const {
        if(!failure.isEmpty())return failure;
        if(activeId()==SpeedEditorProfile::nativeId())return "Create a custom profile before exporting.";
        const auto resolved=[](const QString &file){const QFileInfo info(file);
            return info.exists()?info.canonicalFilePath():info.absoluteFilePath();};
        if(resolved(destination)==resolved(path) || resolved(destination)==resolved(path+".previous"))
            return "Choose an export file outside the profile store.";
        // Export saved assignments only; a draft never implicitly replaces Save.
        return AtomicJsonFile::write(destination,{{"format","opengate-speed-editor-profile"},
            {"version",SpeedEditorProfile::version(saved(activeId()))},
            {"profile",saved(activeId())}})?QString():QString("Cannot export Speed Editor profile.");
    }
    QString importProfile(const QString &source) {
        QByteArray bytes;auto problem=read(source,bytes);if(!problem.isEmpty())return problem;
        QJsonParseError parse;const auto doc=QJsonDocument::fromJson(bytes,&parse);const auto object=doc.object();
        if(parse.error!=QJsonParseError::NoError || !doc.isObject() ||
           !SpeedEditorProfile::fields(object,{"format","version","profile"}) ||
           object["format"]!="opengate-speed-editor-profile" || !supportedVersion(object["version"]) || !object["profile"].isObject())
            return "Invalid or unsupported Speed Editor export.";
        auto profile=object["profile"].toObject();problem=SpeedEditorProfile::validate(profile);
        if(!problem.isEmpty())return problem;
        if(SpeedEditorProfile::version(profile)>object["version"].toInt())return "Assignments require a newer profile version.";
        problem=validName(profile["name"].toString());if(!problem.isEmpty())return problem;
        // Import is additive. Never overwrite an existing profile by imported ID.
        profile["id"]=QUuid::createUuid().toString(QUuid::WithoutBraces);return append(profile);
    }
    QString recoverPrevious() {
        QByteArray bytes;auto problem=read(path+".previous",bytes);QJsonObject recovered;
        if(problem.isEmpty())problem=decode(bytes,recovered);if(!problem.isEmpty())return problem;
        QLockFile lock(path+".lock");if(!lock.tryLock(0))return "Speed Editor profiles are in use.";
        if(QFile::exists(path)) {
            const auto archive=path+".rejected-"+QUuid::createUuid().toString(QUuid::WithoutBraces);
            // Preserve even an oversized invalid file without parsing it.
            if(!QFile::copy(path,archive))return "Cannot preserve the current profile file.";
        }
        if(!AtomicJsonFile::replace(path,bytes))return "Cannot recover previous profiles.";
        const auto before=committedProfile();
        const auto oldSelection=selectionIdentity();
        state=recovered;original=bytes;failure.clear();lock.unlock();
        publishCommitted(before);if(selectionChanged && oldSelection!=selectionIdentity())selectionChanged();return {};
    }
private:
    QString path,failure;QByteArray original;QJsonObject state;
    static bool supportedVersion(const QJsonValue &version) {
        return version==1 || version==2 || version==3 || version==4;
    }
    QString draft(const QJsonObject &controls,const QJsonObject &chords) {
        const auto originalProfile=saved(activeId());
        auto next=state;
        auto drafts=next["drafts"].toObject();
        if(originalProfile["controls"].toObject()==controls && SpeedEditorChords::bindings(originalProfile)==chords)
            drafts.remove(activeId());
        else if(chords.isEmpty() && !originalProfile.contains("chords"))drafts[activeId()]=controls;
        else drafts[activeId()]=QJsonObject{{"controls",controls},{"chords",chords}};
        next["drafts"]=drafts;
        return commit(next);
    }
    QStringList selectionIdentity() const {
        QStringList identity{activeId()};for(const auto &entry:state["profiles"].toArray()){const auto row=entry.toObject();identity.append(row["id"].toString());identity.append(row["name"].toString());}return identity;
    }
    void publishCommitted(const QJsonObject &before) {
        const auto after=committedProfile();
        const auto notify=committedProfileChanged;
        if(before!=after && notify)notify(after);
    }
    static QJsonObject empty() {return {{"version",1},{"active",SpeedEditorProfile::nativeId()},
        {"profiles",QJsonArray{}},{"drafts",QJsonObject{}}};}
    static QString read(const QString &file,QByteArray &bytes) {
        QFile input(file);if(!input.open(QIODevice::ReadOnly) || input.size()>4*1024*1024)
            return "Cannot read Speed Editor profiles (maximum 4 MB).";
        bytes=input.readAll();return input.error()==QFileDevice::NoError?QString():QString("Cannot read Speed Editor profiles.");
    }
    static QString decode(const QByteArray &bytes,QJsonObject &result) {
        QJsonParseError parse;const auto doc=QJsonDocument::fromJson(bytes,&parse);const auto root=doc.object();
        if(parse.error!=QJsonParseError::NoError || !doc.isObject() || !supportedVersion(root["version"]) ||
           !SpeedEditorProfile::fields(root,{"version","active","profiles","drafts"}) ||
           !root["profiles"].isArray() || !root["drafts"].isObject() || root["profiles"].toArray().size()>128)
            return "Invalid or unsupported Speed Editor profile file; original preserved.";
        QSet<QString> ids{SpeedEditorProfile::nativeId()},names{SpeedEditorProfile::nativeName().toCaseFolded()};
        for(const auto &value:root["profiles"].toArray()) {
            if(!value.isObject())return "Invalid device profile entry.";
            const auto entry=value.toObject();auto problem=SpeedEditorProfile::validate(entry);
            if(!problem.isEmpty())return problem;
            if(SpeedEditorProfile::version(entry)>root["version"].toInt())return "Assignments require a newer profile version.";
            const auto id=entry["id"].toString(),name=entry["name"].toString().trimmed().toCaseFolded();
            if(ids.contains(id)||names.contains(name))return "Duplicate Speed Editor profile identity or name.";
            ids.insert(id);names.insert(name);
        }
        if(!ids.contains(root["active"].toString()))return "Active Speed Editor profile is missing.";
        const auto drafts=root["drafts"].toObject();
        for(auto it=drafts.begin();it!=drafts.end();++it) {
            if(it.key()==SpeedEditorProfile::nativeId() || !ids.contains(it.key()) || !it.value().isObject())return "Invalid profile draft.";
            const auto draft=it.value().toObject();
            const bool extended=draft.contains("controls");
            if(extended) {
                if(root["version"]!=4 || !SpeedEditorProfile::fields(draft,{"controls","chords"}) ||
                   !draft["controls"].isObject() || !draft["chords"].isObject())return "Invalid profile draft.";
                const auto error=SpeedEditorProfile::validateChords(draft["chords"].toObject());
                if(!error.isEmpty())return error;
            }
            const auto controls=extended?draft["controls"].toObject():draft;
            const auto problem=SpeedEditorProfile::validateControls(controls);if(!problem.isEmpty())return problem;
            if(SpeedEditorProfile::controlsVersion(controls)>root["version"].toInt())return "Assignments require a newer profile version.";
        }
        result=root;return {};
    }
    QString validName(const QString &name,const QString &except={}) const {
        if(name.trimmed().isEmpty() || name.size()>128)return "Enter a profile name of 1–128 characters.";
        for(const auto &entry:list())if(entry.toObject()["id"]!=except &&
            entry.toObject()["name"].toString().compare(name.trimmed(),Qt::CaseInsensitive)==0)return "A device profile already has that name.";
        return {};
    }
    QString protectedError() const {return failure.isEmpty()?QString("Native Speed Editor is read-only. Create a custom profile first."):failure;}
    QString append(const QJsonObject &profile,bool clearDraft=false) {
        auto next=state;auto entries=next["profiles"].toArray();entries.append(profile);
        if(clearDraft){auto drafts=next["drafts"].toObject();drafts.remove(activeId());next["drafts"]=drafts;}
        next["profiles"]=entries;next["active"]=profile["id"];return commit(next);
    }
    QString commit(QJsonObject next) {
        if(!failure.isEmpty())return failure;
        int version=next["version"].toInt(1);
        for(const auto &entry:next["profiles"].toArray())version=qMax(version,SpeedEditorProfile::version(entry.toObject()));
        const auto drafts=next["drafts"].toObject();
        for(auto it=drafts.begin();it!=drafts.end();++it) {
            const auto draft=it.value().toObject();
            version=qMax(version,draft.contains("controls")?4:SpeedEditorProfile::controlsVersion(draft));
        }
        next["version"]=version;
        const auto bytes=QJsonDocument(next).toJson();QJsonObject checked;const auto problem=decode(bytes,checked);
        if(!problem.isEmpty())return problem;
        if(bytes==original)return {};
        if(bytes.size()>4*1024*1024)return "Device profiles exceed the 4 MB limit.";
        if(!QDir().mkpath(QFileInfo(path).absolutePath()))return "Cannot create device profile folder.";
        QLockFile lock(path+".lock");if(!lock.tryLock(0))return "Speed Editor profiles are in use.";
        QByteArray disk;
        if(QFile::exists(path)) {const auto error=read(path,disk);if(!error.isEmpty())return error;}
        if(disk!=original)return "Speed Editor profiles changed on disk. Reopen the editor before saving.";
        // Keep the pre-upgrade file beyond the rolling .previous checkpoint so
        // an older installed build can recover its supported schema unchanged.
        if(state["version"].toInt()<next["version"].toInt() && !original.isEmpty() &&
           !AtomicJsonFile::replace(path+".version-"+QString::number(state["version"].toInt())+"-"+QUuid::createUuid().toString(QUuid::WithoutBraces),original))
            return "Cannot preserve the previous profile format before upgrading.";
        if(!original.isEmpty() && !AtomicJsonFile::replace(path+".previous",original))return "Cannot preserve previous device profiles.";
        if(!AtomicJsonFile::replace(path,bytes))return "Cannot save Speed Editor profiles.";
        const auto before=committedProfile();
        const auto oldSelection=selectionIdentity();
        state=next;original=bytes;lock.unlock();
        publishCommitted(before);if(selectionChanged && oldSelection!=selectionIdentity())selectionChanged();return {};
    }
};
}
