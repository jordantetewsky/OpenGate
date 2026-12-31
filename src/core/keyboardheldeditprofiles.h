// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardheldeditsession.h"
#include "speededitordialcommands.h"
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QKeySequence>
#include <QJsonParseError>

namespace Unbound {
// Stores held editing operations and their secondary commands by native
// keyboard preset. The original native keyboard shortcuts are never modified.
class KeyboardHeldEditProfiles {
public:
    explicit KeyboardHeldEditProfiles(QString path=settingsProfilePath("KeyboardHeldEdit.json")):path(std::move(path)) {
        QFile file(this->path);if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly) || file.size()>4*1024*1024){failure="Held Edit profiles could not be read.";return;}
        QJsonParseError parse;const auto doc=QJsonDocument::fromJson(file.readAll(),&parse);
        if(parse.error!=QJsonParseError::NoError || !doc.isObject() || doc.object()["version"].toInt()!=1 || !doc.object()["presets"].isObject()) {
            failure="Held Edit profiles have an unsupported format.";return;
        }
        const auto data=doc.object()["presets"].toObject();
        for(auto it=data.begin();it!=data.end();++it) {
            if(it.key().isEmpty() || it.key().size()>512 || !it.value().isObject()){failure="Invalid keyboard preset.";return;}
            const auto entries=it.value().toObject();
            for(auto entry=entries.begin();entry!=entries.end();++entry) {
                if(!validKey(entry.key()) || !validHold(entry.value().toObject())){failure="Invalid held edit assignment.";return;}
            }
        }
        presets=data;
    }
    static QString commandForOperation(int operation) {
        if(operation==int(KeyboardHeldEditSession::Operation::Zoom))return SpeedEditorDialCommands::zoomBoth;
        const QStringList ids{QString(),"speed-editor.native.roll","speed-editor.native.trim-in","speed-editor.native.trim-out","speed-editor.native.audio-level","speed-editor.native.move","speed-editor.native.slip-source","speed-editor.native.slip-destination","speed-editor.native.transition-duration","speed-editor.native.slide"};
        return ids.value(operation);
    }
    static int operationForCommand(const QString &id) {
        for(int operation=1;operation<=int(KeyboardHeldEditSession::Operation::Zoom);++operation)
            if(commandForOperation(operation)==id)return operation;
        return 0;
    }
    QString error() const{return failure;}
    QJsonObject assignments(const QString &preset) const{return presets[preset].toObject();}
    QString replace(const QString &preset,const QJsonObject &entries) {
        for(auto it=entries.begin();it!=entries.end();++it)
            if(!validKey(it.key()) || !validHold(it.value().toObject()))return "Invalid held edit assignment.";
        return write(preset,entries);
    }
    QString assignHold(const QString &preset,const QKeySequence &key,KeyboardHeldEditSession::Operation operation) {
        const auto encoded=key.toString(QKeySequence::PortableText);
        if(!validKey(encoded) || operation==KeyboardHeldEditSession::Operation::None)return "Invalid held edit key or operation.";
        auto entries=assignments(preset);auto hold=entries[encoded].toObject();
        hold["operation"]=int(operation);if(!hold.contains("chords"))hold["chords"]=QJsonObject{};
        entries[encoded]=hold;return write(preset,entries);
    }
    QString assignChord(const QString &preset,const QKeySequence &holdKey,const QKeySequence &secondKey,const QString &command,const QString &label) {
        const auto first=holdKey.toString(QKeySequence::PortableText),second=secondKey.toString(QKeySequence::PortableText);
        auto entries=assignments(preset);auto hold=entries[first].toObject();
        if(!validHold(hold) || !validKey(second) || second==first || !validCommand({{"command",command},{"label",label}}))return "Invalid held edit chord.";
        auto chords=hold["chords"].toObject();chords[second]=QJsonObject{{"command",command},{"label",label}};
        hold["chords"]=chords;entries[first]=hold;return write(preset,entries);
    }
    QString removeChord(const QString &preset,const QKeySequence &holdKey,const QKeySequence &secondKey) {
        const auto first=holdKey.toString(QKeySequence::PortableText);auto entries=assignments(preset);auto hold=entries[first].toObject();
        if(hold.isEmpty())return {};
        auto chords=hold["chords"].toObject();chords.remove(secondKey.toString(QKeySequence::PortableText));hold["chords"]=chords;
        entries[first]=hold;return write(preset,entries);
    }
    QString removeHold(const QString &preset,const QKeySequence &key) {
        auto entries=assignments(preset);entries.remove(key.toString(QKeySequence::PortableText));return write(preset,entries);
    }
    KeyboardHeldEditSession::Binding binding(const QString &preset,const QKeySequence &key) const {
        return decodeBinding(assignments(preset)[key.toString(QKeySequence::PortableText)].toObject());
    }
    static KeyboardHeldEditSession::Binding decodeBinding(const QJsonObject &hold) {
        if(!validHold(hold))return {};
        KeyboardHeldEditSession::Binding result;result.operation=KeyboardHeldEditSession::Operation(hold["operation"].toInt());
        const auto chords=hold["chords"].toObject();
        for(auto it=chords.begin();it!=chords.end();++it)result.chords.emplace(std::uint32_t(QKeySequence::fromString(it.key(),QKeySequence::PortableText)[0]),it.value().toObject()["command"].toString().toStdString());
        return result;
    }
private:
    QString path,failure;QJsonObject presets;
    static bool validKey(const QString &text) {
        const auto key=QKeySequence::fromString(text,QKeySequence::PortableText);
        return !key.isEmpty() && key.count()==1 && key.toString(QKeySequence::PortableText)==text;
    }
    static bool validCommand(const QJsonObject &value) {
        return value.size()==2 && value["command"].isString() && !value["command"].toString().isEmpty() &&
            value["command"].toString().size()<=2048 && value["label"].isString();
    }
    static bool validHold(const QJsonObject &hold) {
        const auto operation=hold["operation"].toInt();
        if(hold.size()!=2 || operation<1 || operation>int(KeyboardHeldEditSession::Operation::Zoom) || !hold["chords"].isObject())return false;
        const auto chords=hold["chords"].toObject();
        for(auto it=chords.begin();it!=chords.end();++it)if(!validKey(it.key()) || !validCommand(it.value().toObject()))return false;
        return true;
    }
    QString write(const QString &preset,const QJsonObject &entries) {
        if(!failure.isEmpty())return failure;
        if(preset.isEmpty() || preset.size()>512)return "Select a saved native keyboard preset first.";
        auto next=presets;if(entries.isEmpty())next.remove(preset);else next[preset]=entries;
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) || !AtomicJsonFile::write(path,{{"version",1},{"presets",next}}))return "Could not save held edit assignments.";
        presets=next;return {};
    }
};
}
