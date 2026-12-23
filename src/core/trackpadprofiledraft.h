// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadpreferences.h"
#include <memory>

namespace Unbound {
// Edits a single active profile in memory. Global enable is independent and
// immediately persisted; gesture settings reach the runtime only on Save.
class TrackpadProfileDraft {
public:
    explicit TrackpadProfileDraft(std::shared_ptr<TrackpadPreferences> preferences):preferences(std::move(preferences)){reload();}
    TrackpadPreferences::Value value;
    bool dirty() const{return modified;}
    void changed(){modified=true;}
    void reload(){if(preferences)value=preferences->value();modified=false;}
    QString save() {
        if(!preferences)return "Trackpad profile is unavailable.";
        TrackpadPreferences::copyGlobal(preferences->value(),value);
        const auto error=preferences->save(value);if(error.isEmpty())modified=false;
        return error;
    }
    QString saveAs(const QString &name) {
        if(!preferences)return "Trackpad profile is unavailable.";
        const auto error=preferences->createFrom(name,value);if(error.isEmpty())reload();return error;
    }
    QString setGlobal(const TrackpadPreferences::Value &next) {
        if(!preferences)return "Trackpad profile is unavailable.";
        const auto error=preferences->saveGlobal(next);
        if(error.isEmpty())TrackpadPreferences::copyGlobal(next,value);
        return error;
    }
    QString setEnabled(bool enabled) {auto next=value;next.enabled=enabled;return setGlobal(next);}
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    bool modified=false;
};
}
