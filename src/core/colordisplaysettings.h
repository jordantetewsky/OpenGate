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
    struct Wheel {
        bool reversed=false,flick=true;
        QJsonObject json() const {return {{"reversed",reversed},{"flick",flick}};}
        static Wheel read(const QJsonObject &object) {
            return {object["reversed"].toBool(false),object["flick"].toBool(true)};
        }
    };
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
        const auto placement=root["markerWheel"].toInt(MarkerLine::Playhead);
        if(placement>=MarkerLine::Playhead && placement<=MarkerLine::Center)
            line.placement=MarkerLine::Placement(placement);
        const auto clip=root["clipWheel"].toInt(-1);
        if(clip>=MarkerLine::Playhead && clip<=MarkerLine::Center)clipPlacement=clip;
        markerInput=Wheel::read(root["markerInput"].toObject());
        clipInput=Wheel::read(root["clipInput"].toObject());
        dialogAfterSelection=root["markerDialogAfterSelection"].toBool(false);
        includeRulerMarkers=root["includeRulerMarkersInAllTracks"].toBool(true);
    }
    bool texturesEnabled() const {
        return textures;
    }
    MarkerLine markerLine() const {return preview.value_or(line);}
    bool previewingMarkerLine() const {return preview.has_value();}
    void subscribeMarkerPreview(QObject *owner,std::function<void()> repaint) {
        previewOwner=owner;
        previewRepaint=std::move(repaint);
    }
    void previewMarkerLine(std::optional<MarkerLine> value) {
        preview=value;
        if(previewOwner && previewRepaint)previewRepaint();
    }
    int clipWheel() const {return clipPlacement;}
    Wheel wheelInput(bool marker) const {return marker?markerInput:clipInput;}
    bool openMarkerDialog() const {return dialogAfterSelection;}
    bool rulerMarkersInAllTracks() const {return includeRulerMarkers;}
    QString setRulerMarkersInAllTracks(bool enabled) {
        if(enabled==includeRulerMarkers)return {};
        includeRulerMarkers=enabled;
        const auto error=save(textures,line);
        if(!error.isEmpty())includeRulerMarkers=!enabled;
        return error;
    }
    QString setWheelInput(bool marker,Wheel next) {
        auto &wheel=marker?markerInput:clipInput;
        const auto previous=wheel;
        wheel=next;
        const auto error=save(textures,line);
        if(!error.isEmpty())wheel=previous;
        return error;
    }
    QString setOpenMarkerDialog(bool enabled) {
        const auto previous=dialogAfterSelection;
        dialogAfterSelection=enabled;
        const auto error=save(textures,line);
        if(!error.isEmpty())dialogAfterSelection=previous;
        return error;
    }
    QString setClipWheel(int value) {
        if(value < -1 || value > MarkerLine::Center)return "Invalid clip wheel placement.";
        return save(textures,line,value);
    }
    QString setMarkerLine(MarkerLine value) {
        if(preview)previewMarkerLine({});
        if(value.thickness<1 || value.thickness>6 || value.style<MarkerLine::Solid || value.style>MarkerLine::Dotted ||
           value.layer<MarkerLine::BehindClips || value.layer>MarkerLine::AbovePlayhead ||
           value.opacity<0 || value.opacity>100 || value.placement<MarkerLine::Playhead || value.placement>MarkerLine::Center)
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
        return save(value,next,clipPlacement);
    }
    QString save(bool value,MarkerLine next,int clip) {
        if (!problem.isEmpty())
            return problem;
        if (!QDir().mkpath(QFileInfo(path).absolutePath()))
            return "Cannot create color display preference directory.";
        const auto bytes =
            QJsonDocument(QJsonObject{{"schema", "com.cinewaltz.opengate.color-display.v1"},
                                      {"textures", value},
                                      {"markerWheel",int(next.placement)},
                                      {"clipWheel",clip},
                                      {"markerInput",markerInput.json()},
                                      {"clipInput",clipInput.json()},
                                      {"markerDialogAfterSelection",dialogAfterSelection},
                                      {"includeRulerMarkersInAllTracks",includeRulerMarkers},
                                      {"markerLine",MarkerLineOverrides{next.visible,next.thickness,next.style,
                                                                         next.layer,next.tint,next.opacity}.json()}})
                .toJson();
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
            return "Cannot save color display preferences; previous setting retained.";
        textures = value;
        line=next;
        clipPlacement=clip;
        notify();
        return {};
    }
    void notify() {
        const auto current = listeners;
        for (const auto &entry : current)
            if (entry.owner && entry.changed)
                entry.changed(textures);
        for (int i = listeners.size() - 1; i >= 0; --i)
            if (!listeners[i].owner)
                listeners.removeAt(i);
    }

    struct Listener {
        QPointer<QObject> owner;
        std::function<void(bool)> changed;
    };
    QVector<Listener> listeners;
    QString path, problem;
    bool textures = true;
    MarkerLine line;
    std::optional<MarkerLine> preview;
    QPointer<QObject> previewOwner;
    std::function<void()> previewRepaint;
    int clipPlacement=-1;
    Wheel markerInput,clipInput;
    bool dialogAfterSelection=false;
    bool includeRulerMarkers=true;
};
} // namespace Unbound
