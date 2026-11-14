// SPDX-License-Identifier: MIT
#pragma once
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>

namespace Unbound {
// Owns the nonrotating, GUI-thread trace artifact for one explicitly armed
// capture. Native callbacks only fill the bounded recorder, never this file.
class SpeedEditorTraceFile {
public:
    bool open(const QString &directory,const QString &session) {
        if(file.isOpen())return false;
        if(!QDir().mkpath(directory))return false;
        file.setFileName(directory+"/speed-editor-native-"+session+".jsonl");
        failed=!file.open(QIODevice::WriteOnly|QIODevice::NewOnly);
        return !failed;
    }
    bool append(const QString &event,QJsonObject fields) {
        if(!file.isOpen() || failed)return false;
        fields.insert("event","speed-editor.input-trace."+event);
        const auto line=QJsonDocument(fields).toJson(QJsonDocument::Compact)+'\n';
        failed=file.write(line)!=line.size();return !failed;
    }
    bool flush() {
        if(!file.isOpen() || failed)return false;
        failed=!file.flush();return !failed;
    }
    void close() {file.close();}
    bool isOpen() const {return file.isOpen();}
    bool healthy() const {return file.isOpen() && !failed;}
    QString path() const {return file.fileName();}
private:
    QFile file;
    bool failed=false;
};
}
