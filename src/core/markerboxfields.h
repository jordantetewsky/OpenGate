// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include "markertext.h"
#include <QJsonArray>
#include <QMap>
#include <QSet>
#include <QObject>
#include <functional>

namespace Unbound {
// Column preferences are shared across timelines. Box placement is stored separately.
class MarkerBoxFields : public QObject {
public:
    explicit MarkerBoxFields(QString path=settingsProfilePath("MarkerBoxFields.json")):path(std::move(path)) {
        QFile file(this->path);
        if(!file.open(QIODevice::ReadOnly) || file.size()>16384)return;
        const auto settings=QJsonDocument::fromJson(file.readAll()).object();
        const auto values=settings.value("fields");
        if(!values.isArray())return;
        selected.clear();
        for(const auto &value:values.toArray())if(value.isString())selected.insert(value.toString());
        // Older layouts could omit the start of a displayed duration. Pair
        // them on upgrade, then honor the user's independent field choices.
        if(!settings.contains("version") && selected.contains("Duration"))selected.insert("Start TC");
    }
    bool includes(const QString &field) const {return selected.contains(field);}
    QString layoutPath() const {return QFileInfo(path).dir().filePath("MarkerBoxLayouts.json");}
    void observe(QObject *owner,std::function<void()> refresh) {
        observers.insert(owner,std::move(refresh));
        connect(owner,&QObject::destroyed,this,[this,owner]{observers.remove(owner);});
    }
    bool set(const QString &field,bool enabled) {
        auto next=selected;
        if(enabled)next.insert(field);
        else next.remove(field);
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) ||
           !AtomicJsonFile::write(path,{{"version",2},{"fields",QJsonArray::fromStringList(next.values())}}))return false;
        selected=next;
        const auto owners=observers.keys();
        for(auto *owner:owners)if(observers.contains(owner))observers.value(owner)();
        return true;
    }
    static QStringList defaults(){return {"Start TC","End TC","Name","Notes","Duration","Marker Number","Color"};}
private:
    QString path;
    QHash<QObject *,std::function<void()>> observers;
    QSet<QString> selected{"Start TC","End TC","Name","Notes","Duration"};
};

struct MarkerBoxContent {
    MarkerText text;
    QMap<QString,QString> columns;
    QStringList fields() const {
        auto result=MarkerBoxFields::defaults();
        for(const auto &name:columns.keys())if(!result.contains(name))result.append(name);
        return result;
    }
    QString additional(const MarkerBoxFields &selection) const {
        QStringList values;
        for(const auto &name:fields()) {
            if(name=="Start TC" || name=="End TC" || name=="Name" || name=="Notes" || name=="Duration")continue;
            if(selection.includes(name) && !columns.value(name).isEmpty())values.append(name+"  "+columns.value(name));
        }
        return values.join("   ");
    }
};
}
