// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include "markertext.h"
#include <QJsonArray>
#include <QMap>
#include <QSet>

namespace Unbound {
// Only the chosen columns survive a restart. Marker content, position and
// visibility belong to the open timeline.
class MarkerBoxFields {
public:
    explicit MarkerBoxFields(QString path=settingsProfilePath("MarkerBoxFields.json")):path(std::move(path)) {
        QFile file(this->path);
        if(!file.open(QIODevice::ReadOnly) || file.size()>16384)return;
        const auto values=QJsonDocument::fromJson(file.readAll()).object().value("fields");
        if(!values.isArray())return;
        selected.clear();
        for(const auto &value:values.toArray())if(value.isString())selected.insert(value.toString());
    }
    bool includes(const QString &field) const {return selected.contains(field);}
    bool set(const QString &field,bool enabled) {
        auto next=selected;
        if(enabled)next.insert(field);
        else next.remove(field);
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) ||
           !AtomicJsonFile::write(path,{{"fields",QJsonArray::fromStringList(next.values())}}))return false;
        selected=next;
        return true;
    }
    static QStringList defaults(){return {"Start TC","End TC","Name","Notes","Duration","Marker Number","Color"};}
private:
    QString path;
    QSet<QString> selected{"Start TC","End TC","Name","Notes"};
};

struct MarkerBoxContent {
    MarkerText text;
    QMap<QString,QString> columns;
    QStringList fields() const {
        auto result=MarkerBoxFields::defaults();
        for(const auto &name:columns.keys())if(!result.contains(name))result.append(name);
        return result;
    }
    QString display(const MarkerBoxFields &selection) const {
        QStringList lines;
        const auto start=selection.includes("Start TC")?text.time:QString{};
        const auto end=selection.includes("End TC")?columns.value("End TC"):QString{};
        if(!start.isEmpty() && !end.isEmpty())lines.append(start+"  –  "+end);
        else if(!start.isEmpty() || !end.isEmpty())lines.append(start+end);
        const MarkerText body{{},selection.includes("Name")?text.name:QString{},
                               selection.includes("Notes")?text.notes:QString{}};
        if(!body.combined().isEmpty())lines.append(body.combined());
        for(const auto &name:fields()) {
            if(name=="Start TC" || name=="End TC" || name=="Name" || name=="Notes")continue;
            if(selection.includes(name) && !columns.value(name).isEmpty())lines.append(name+"  "+columns.value(name));
        }
        return lines.join('\n');
    }
};
}
