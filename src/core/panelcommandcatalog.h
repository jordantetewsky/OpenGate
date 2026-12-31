// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/resolveintegration.h"
#include "panelshortcuteditor.h"
#include "nativekeyboardnavigation.h"
#include "nativepresetbindings.h"
#include "nativespeededitorkeyboardbindings.h"
#include "markercolorcommands.h"
#include "nativeshortcutcontext.h"
#include "pagecontext.h"
#include "timelineshortcutcoordinates.h"
#include <QPointer>

namespace Unbound {
// Owns command identity, shortcut context and editor lifetime. Panel transitions
// are callbacks; this module never reaches into the manager or panel sessions.
class PanelCommandCatalog : public PanelCommands {
public:
    PanelCommandCatalog(QWidget *owner, std::function<bool()> running)
        : PanelCommands(owner), nativeEditor(this)
    {
        nativeShortcutDispatch=TimelineShortcutCoordinates::dispatch;
        // Native assignments must work on an ordinary app launch. Keep an
        // explicit recovery opt-out; malformed overrides do not enable input.
        const auto mode=qEnvironmentVariable("OPENGATE_NATIVE_PRESET_SHORTCUTS");
        const bool enabled=mode.isEmpty() || mode=="1";
        logEvent("command.preset.provider",{{"enabled",enabled},{"mode",mode.isEmpty()?"normal-launch":mode}});
        if (enabled) {
            preset=new NativePresetBindings(this,qEnvironmentVariable("OPENGATE_PRESET_DIRECTORY",
                nativePresetDirectory()));
            preset->changed=[this]{if(keyboardPresetChanged)keyboardPresetChanged();if(keyboardProfileChanged)keyboardProfileChanged();};
            nativeMatch=[this](const QKeySequence &pressed) { return matchPreset(pressed); };
            nativeOwnedShortcut=[this](const QKeySequence &pressed) {
                const auto &snapshot=preset->snapshot();
                if (!snapshot.error.isEmpty()) return false;
                for (const auto &owner:snapshot.owners.value(pressed.toString(QKeySequence::PortableText)))
                    if (owner.startsWith("OpenGate - ")) return true;
                return false;
            };
            legacyBacktickAllowed=[this] {
                const auto &snapshot=preset->snapshot();
                // An explicitly present native command row is authoritative,
                // including an empty assignment. Clearing it cannot resurrect
                // a different binding from the legacy settings file.
                return snapshot.error.isEmpty() && !snapshot.commands.contains("OpenGate - Maximize-Restore Hovered Panel");
            };
        }
        context=[owner,running] {
            auto window=panelWindow(QApplication::activeWindow());
            return running() && window && (window==owner || window->objectName()=="UiMainWindow" ||
                window->objectName().startsWith("unboundFloating_"));
        };
    }
    void addPanel(const QString &name,const QString &label,std::function<bool()> available,
                  std::function<void()> toggle,std::function<void()> expand)
    {
        add({"panel.toggle."+name,"Show / Hide "+label,available,std::move(toggle)});
        add({"panel.expand."+name,"Maximize / Restore "+label,std::move(available),std::move(expand)});
    }
    void addNavigation(std::function<bool()> available,std::function<QString()> toggle)
    {
        add({"panel.toggle.page-navigation","Show / Hide Page Navigation",std::move(available),[toggle] {
            const auto error=toggle();
            logEvent("command.footer.result",{{"success",error.isEmpty()},{"error",error}});
        }});
    }
    void showEditor()
    {
        if(customizationPanelRequested){customizationPanelRequested();return;}
        if (!nativeEditor.open("OpenGate"))
            logEvent("keyboard.native.unavailable",{{"origin","opengate-command-menu"},{"duplicate_editor_opened",false}});
    }
    std::function<void()> customizationPanelRequested,keyboardPresetChanged,keyboardProfileChanged;
    QJsonObject nativeSpeedEditorKeyboardActions() const {return preset?NativeSpeedEditorKeyboardBindings::actions(preset->snapshot()):QJsonObject{};}
    QString markerShortcut(const QKeySequence &sequence,const QString &page) const {
        if(!preset || !preset->snapshot().error.isEmpty())return {};
        return MarkerColorCommands::shortcut(preset->snapshot().owners.value(sequence.toString(QKeySequence::PortableText)),page,sequence);
    }
    QJsonObject nativeHeldKeyboardBindings() const {return preset?NativeSpeedEditorKeyboardBindings::bindings(preset->snapshot()):QJsonObject{};}
    QStringList keyboardPresets() const{return preset && preset->committedSnapshot().error.isEmpty()?preset->committedSnapshot().presets:QStringList{};}
    void refreshKeyboardPreset(){if(preset)preset->reload();}
    QString displayedKeyboardPreset() const{return preset && preset->committedSnapshot().error.isEmpty()?preset->committedSnapshot().preset:QString();}
    QString activeKeyboardPreset() const {return preset && preset->snapshot().error.isEmpty()?preset->snapshot().preset:QString();}
    QKeySequence nativeEditClipToggleShortcut() const {
        return preset && currentWorkspacePage(resolveMainWindow())=="edit"?NativePresetBindings::editClipToggleShortcut(preset->snapshot()):QKeySequence{};
    }
    QStringList nativeShortcutOwners(const QKeySequence &sequence) const {
        if(!preset || currentWorkspacePage(resolveMainWindow())!="edit" ||
           !preset->snapshot().error.isEmpty() || !preset->snapshot().present)return {};
        return preset->snapshot().owners.value(sequence.toString(QKeySequence::PortableText));
    }
private:
    static QString presetLabel(const Command &command,const NativePresetSnapshot &snapshot) {
        auto label=command.label;
        if(command.id=="edit.inspector.stabilize")label="Edit - Stabilize";
        else if(command.id=="edit.timeline.fixed-playhead")label="Edit - Toggle Fixed Playhead";
        else if(command.id=="panel.expand.hovered")label="Maximize-Restore Hovered Panel";
        else label.replace(" / ","-");
        const auto current="OpenGate - "+label;
        // An explicit new row, including a cleared assignment, takes precedence.
        if(!snapshot.commands.contains(current)) {
            if(command.id=="panel.toggle.openGateGestureMonitor")return "OpenGate - Show-Hide Gesture Monitor";
            if(command.id=="panel.expand.openGateGestureMonitor")return "OpenGate - Maximize-Restore Gesture Monitor";
        }
        return current;
    }
    NativeMatch matchPreset(const QKeySequence &pressed) const {
        const auto page=currentWorkspacePage(resolveMainWindow());
        if(!preset || !preset->snapshot().error.isEmpty())return {};
        const auto &snapshot=preset->snapshot();
        QString id,label;
        for(const auto &command:entries()) {
            const bool wheel = command.id=="clip-color.selector" || command.id==MarkerColorCommands::selectorId();
            if (page!="edit" && command.id!="page.switch.opengate" && !(page=="fairlight" && wheel)) continue;
            const auto nativeLabel=presetLabel(command,snapshot);
            if(!snapshot.commands.value(nativeLabel).contains(pressed) || !shortcutEligible(command.id) || !command.available || !command.available())continue;
            if(!id.isEmpty() && id!=command.id)return {{},"ambiguous-opengate-assignment"};
            id=command.id;label=nativeLabel;
        }
        if(id.isEmpty())return {};
        if(pressed.count()!=1)return {{},"multi-chord-not-supported"};
        for(const auto &other:snapshot.owners.value(pressed.toString(QKeySequence::PortableText))) {
            if(other==label)continue;
            bool disjoint=false;
            for(const auto &command:entries()) if(presetLabel(command,snapshot)==other)
                disjoint=!PanelCommandContext::overlaps(commandScope(id),command.scope);
            if(disjoint)continue;
            if(!NativeShortcutContext::active(other,page,focusedTarget().panel))continue;
            return {{},"native-preset-conflict: "+other};
        }
        return {id,{}};
    }
    NativePresetBindings *preset=nullptr;
    NativeKeyboardNavigation nativeEditor;
};
}
