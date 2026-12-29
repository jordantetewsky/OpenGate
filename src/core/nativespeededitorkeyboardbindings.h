// SPDX-License-Identifier: MIT
#pragma once
#include "nativepresetbindings.h"
#include "keyboardheldeditsession.h"

namespace Unbound {
// Translate Resolve-owned, saved shortcut assignments for the native Speed
// Editor workflow targets into the existing keyboard input operations.
class NativeSpeedEditorKeyboardBindings {
public:
    static QJsonObject bindings(const NativePresetSnapshot &preset) {
        if(!preset.present || !preset.error.isEmpty())return {};
        QJsonObject result;
        using Operation=KeyboardHeldEditSession::Operation;
        const QPair<QString,Operation> commands[]={
            {"Roll",Operation::Roll},{"Trim In",Operation::TrimIn},
            {"Trim Out",Operation::TrimOut},{"Audio Level",Operation::AudioLevel},{"Move",Operation::Move},
            {"Slip Source",Operation::SlipSource},{"Slip Destination",Operation::SlipDestination},
            {"Transition Duration",Operation::TransitionDuration},{"Slide",Operation::Slide}};
        for(const auto &command:commands) {
            const auto label="OpenGate - Speed Editor - "+command.first+" (Hold + Jog)";
            for(const auto &key:preset.commands.value(label)) {
                const auto encoded=key.toString(QKeySequence::PortableText);
                // Never consume a key belonging to another native command.
                if(key.count()!=1 || preset.owners.value(encoded)!=QStringList{label})continue;
                result[encoded]=QJsonObject{{"operation",int(command.second)},{"chords",QJsonObject{}}};
            }
        }
        return result;
    }
    static QJsonObject actions(const NativePresetSnapshot &preset) {
        if(!preset.present || !preset.error.isEmpty())return {};
        QJsonObject result;
        const QPair<QString,QString> commands[]={
            {"Smart Insert","smart-insert"},{"Append","append"},{"Ripple Overwrite","ripple-overwrite"},
            {"Close Up","close-up"},{"Place on Top","place-on-top"},{"Source Overwrite","source-overwrite"},
            {"Shuttle","shuttle"},{"Jog","jog"},{"Scroll","scroll"}};
        for(const auto &command:commands) {
            const auto label="OpenGate - Speed Editor - "+command.first;
            for(const auto &key:preset.commands.value(label)) {
                const auto encoded=key.toString(QKeySequence::PortableText);
                if(key.count()==1 && preset.owners.value(encoded)==QStringList{label})result[encoded]=command.second;
            }
        }
        const QString selector = "OpenGate - Clip Color Selector";
        for (const auto &key : preset.commands.value(selector)) {
            const auto encoded = key.toString(QKeySequence::PortableText);
            if (key.count() == 1 && preset.owners.value(encoded) == QStringList{selector})
                result[encoded] = "clip-color-selector";
        }
        return result;
    }
};
}
