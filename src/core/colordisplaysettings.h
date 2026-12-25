// SPDX-License-Identifier: MIT
#pragma once
#include "settingsprofile.h"
#include "markerline.h"
#include <QApplication>
#include <QFileInfo>
#include <QPointer>
#include <QSaveFile>
#include <QVector>
#include <functional>
namespace Unbound {
// Own local display preferences. No preset, clip assignment, project
// metadata or native editing-history writes occur here.
class ColorDisplaySettings : public QObject {
  public:
    static ColorDisplaySettings *shared() {
        static QPointer<ColorDisplaySettings> instance;
        if (!instance && qApp && !QCoreApplication::closingDown())
            instance = new ColorDisplaySettings(
                qApp, qEnvironmentVariable("OPENGATE_COLOR_DISPLAY_FILE",
                                           settingsProfilePath("ColorDisplay.json")));
        return instance;
    }
    static bool showTextures() {
        const auto display = shared();
        return !display || display->texturesEnabled();
    }
    ColorDisplaySettings(QObject *owner, QString location)
        : QObject(owner), path(std::move(location)) {
        QFile file(path);
        if (!file.exists())
            return;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 4096) {
            problem = "Cannot read color display preferences.";
            return;
        }
        QJsonParseError parse;
        const auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
        const auto root = doc.object();
        if (parse.error != QJsonParseError::NoError ||
            root["schema"] != "com.cinewaltz.opengate.color-display.v1" ||
            !root["textures"].isBool()) {
            problem = "Invalid color display preferences; original file retained.";
            return;
        }
        textures = root["textures"].toBool();
        const auto setting=MarkerLineOverrides::read(root["markerLine"].toObject());
        if(!setting || (root.contains("markerLine") && !root["markerLine"].isObject())) {
            problem="Invalid marker line preferences; original file retained.";
            return;
        }
        line=setting->resolve({});
    }
    bool texturesEnabled() const {
        return textures;
    }
    MarkerLine markerLine() const {return line;}
    QString setMarkerLine(MarkerLine value) {
        if(value.thickness<1 || value.thickness>6 || value.style<MarkerLine::Solid || value.style>MarkerLine::Dotted)
            return "Invalid marker line setting.";
        return save(textures,value);
    }
    QString error() const {
        return problem;
    }
    void subscribe(QObject *owner, std::function<void(bool)> changed) {
        listeners.append({owner, std::move(changed)});
    }
    QString setTexturesEnabled(bool value) {
        if (value == textures)
            return {};
        return save(value,line);
    }
  private:
    QString save(bool value,MarkerLine next) {
        if (!problem.isEmpty())
            return problem;
        if (!QDir().mkpath(QFileInfo(path).absolutePath()))
            return "Cannot create color display preference directory.";
        const auto bytes =
            QJsonDocument(QJsonObject{{"schema", "com.cinewaltz.opengate.color-display.v1"},
                                      {"textures", value},
                                      {"markerLine",MarkerLineOverrides{next.visible,next.thickness,next.style}.json()}})
                .toJson();
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
            return "Cannot save color display preferences; previous setting retained.";
        textures = value;
        line=next;
        const auto current = listeners;
        for (const auto &entry : current)
            if (entry.owner && entry.changed)
                entry.changed(value);
        for (int i = listeners.size() - 1; i >= 0; --i)
            if (!listeners[i].owner)
                listeners.removeAt(i);
        return {};
    }

    struct Listener {
        QPointer<QObject> owner;
        std::function<void(bool)> changed;
    };
    QVector<Listener> listeners;
    QString path, problem;
    bool textures = true;
    MarkerLine line;
};
} // namespace Unbound
