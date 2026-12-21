// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletapprofiles.h"
#include <QFileDialog>
#include <QMessageBox>

namespace Unbound {
// Transfers only the Double Tap layer, preserving its per-key and default delays.
class KeyboardDoubleTapTransfer {
public:
    struct Layer {
        QJsonObject assignments,keyIntervals;
        int interval=KeyboardDoubleTapProfiles::defaultIntervalMs;
    };
    void copy(const QString &preset,const Layer &value){source=preset;copied=value;}
    bool canPaste(const QString &preset) const{return !source.isEmpty() && !preset.isEmpty() && source!=preset;}
    Layer clipboard() const{return copied;}
    static QString exportFile(const QString &path,const Layer &value) {
        return AtomicJsonFile::write(path,{{"version",1},{"type","OpenGate Double Tap"},{"assignments",value.assignments},
            {"keyTimingMs",value.keyIntervals},{"defaultTimingMs",value.interval}})?QString():QString("Could not export Double Tap keys.");
    }
    static QString importFile(const QString &path,Layer &value) {
        QFile file(path);if(!file.open(QIODevice::ReadOnly)||file.size()>4*1024*1024)return "Could not read Double Tap keys.";
        QJsonParseError parse;const auto doc=QJsonDocument::fromJson(file.readAll(),&parse);const auto data=doc.object();
        if(parse.error!=QJsonParseError::NoError || data["version"].toInt()!=1 || data["type"].toString()!="OpenGate Double Tap" ||
            !data["assignments"].isObject() || !data["keyTimingMs"].isObject() || !data["defaultTimingMs"].isDouble() ||
            data["defaultTimingMs"].toDouble()!=data["defaultTimingMs"].toInt())return "Invalid Double Tap export.";
        Layer candidate{data["assignments"].toObject(),data["keyTimingMs"].toObject(),data["defaultTimingMs"].toInt()};
        const auto error=KeyboardDoubleTapProfiles::validateLayer(candidate.assignments,candidate.interval,candidate.keyIntervals);
        if(error.isEmpty())value=candidate;
        return error;
    }
private:
    QString source;Layer copied;
};
}
