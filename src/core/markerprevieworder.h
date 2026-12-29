// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QObject>
#include <QUuid>
#include <functional>

namespace Unbound {
// One local preference per project. Reading a cached order never touches disk.
class MarkerPreviewOrder : public QObject {
public:
    explicit MarkerPreviewOrder(QString directory=settingsProfilePath("MarkerPreview"))
        : directory(std::move(directory)) {}
    std::function<void()> changed;
    QUuid project() const { return active; }
    bool notesFirst() const { return reversed; }
    void select(QUuid id) {
        if (id==active) return;
        active=id;
        reversed=false;
        if (active.isNull()) return;
        QFile file(path());
        if (!file.open(QIODevice::ReadOnly) || file.size()>1024) return;
        const auto object=QJsonDocument::fromJson(file.readAll()).object();
        reversed=object["notesFirst"].toBool(false);
    }
    bool set(QUuid id, bool value) {
        if (id.isNull() || id!=active) return false;
        if (value==reversed) return true;
        if (!QDir().mkpath(directory) || !AtomicJsonFile::write(path(),{{"notesFirst",value}})) return false;
        reversed=value;
        if (changed) changed();
        return true;
    }
private:
    QString directory;
    QUuid active;
    bool reversed=false;
    QString path() const { return directory+"/"+active.toString(QUuid::WithoutBraces)+".json"; }
};
}
