// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletapprofiles.h"
#include "gesturespeedshortcut.h"
#include "keyboardheldeditprofiles.h"
#include <QHash>

namespace Unbound {
// Drafts remain attached to the native preset selected during editing. Only
// Save publishes the sidecar layers to the runtime, including the latency.
class KeyboardLayerDraft {
public:
    struct Entry {QJsonObject doubles,holds,keyIntervals;int interval=KeyboardDoubleTapProfiles::defaultIntervalMs;QKeySequence speedKey{};};
    KeyboardLayerDraft(KeyboardDoubleTapProfiles &doubleProfiles,KeyboardHeldEditProfiles &holdProfiles,
                       GestureSpeedShortcut &speedKeys=GestureSpeedShortcut::shared())
        :doubleProfiles(doubleProfiles),holdProfiles(holdProfiles),speedKeys(speedKeys){}
    Entry &entry(const QString &preset) {
        if(!drafts.contains(preset) || !dirty(preset)){const auto value=committed(preset);drafts.insert(preset,value);baselines.insert(preset,value);}
        return drafts[preset];
    }
    bool dirty(const QString &preset) const {
        if(!drafts.contains(preset))return false;
        const auto a=drafts.value(preset),b=baselines.value(preset);
        return a.doubles!=b.doubles || a.holds!=b.holds || a.keyIntervals!=b.keyIntervals || a.interval!=b.interval || a.speedKey!=b.speedKey;
    }
    QString save(const QString &preset) {
        const auto value=entry(preset),before=committed(preset);
        if(value.doubles!=before.doubles || value.keyIntervals!=before.keyIntervals || value.interval!=before.interval) {
            const auto error=doubleProfiles.replace(preset,value.doubles,value.interval,value.keyIntervals);if(!error.isEmpty())return error;
        }
        if(value.holds!=before.holds) {
            const auto error=holdProfiles.replace(preset,value.holds);if(!error.isEmpty())return error;
        }
        if(value.speedKey!=before.speedKey && !speedKeys.save(preset,value.speedKey))
            return "Could not save Cycle Gesture Speed.";
        revert(preset);return {};
    }
    void revert(const QString &preset){drafts.remove(preset);baselines.remove(preset);}
private:
    KeyboardDoubleTapProfiles &doubleProfiles;
    KeyboardHeldEditProfiles &holdProfiles;
    GestureSpeedShortcut &speedKeys;
    QHash<QString,Entry> drafts,baselines;
    Entry committed(const QString &preset) const {
        return {doubleProfiles.assignments(preset),holdProfiles.assignments(preset),doubleProfiles.keyIntervals(preset),doubleProfiles.intervalMs(preset),speedKeys.key(preset)};
    }
};
}
