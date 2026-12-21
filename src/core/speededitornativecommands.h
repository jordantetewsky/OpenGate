// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include <QVector>

namespace Unbound::SpeedEditorNativeCommands {
// Semantic descriptors for recovered native operations, not native QAction IDs
// or callable addresses. The platform dispatcher must independently establish
// image/context/lifecycle support before executing any saved descriptor.
enum class Lifecycle { PressRelease, BeginDialEnd, SelectPersistentMode };
struct Descriptor {
    QString id;
    QString key;
    QString name;
    QString semantics;
    Lifecycle lifecycle;
    QStringList supportedGestures;
    QString evidence;
};

inline const QVector<Descriptor> &entries() {
    // Evidence and limits: opengate-speed-editor-native-trace-20261111.md and
    // opengate-speed-editor-ownership-20261112.md. Deliberately not every legend
    // is promoted to a function, nor every native gesture to a one-shot command.
    static const QVector<Descriptor> result{
        {"speed-editor.native.smart-insert","smart_insrt","Smart Insert",
         "Smart Insert with native press and release behavior in the current editing context.",
         Lifecycle::PressRelease,{"press"},"Native selector 308; detector name SMART INSERT at 0x11ce6d601."},
        {"speed-editor.native.append","appnd","Append",
         "Append with native press and release behavior. Alternate CLIP behavior depends on the original key's native gesture handling.",
         Lifecycle::PressRelease,{"press"},"Native selector 309; APPND detector and callbacks 0x1046c3660/0x1046c3700."},
        {"speed-editor.native.ripple-overwrite","ripl_owr","Ripple Overwrite",
         "Ripple Overwrite with native press, release and completion behavior.",
         Lifecycle::PressRelease,{"press"},"Native selector 310; RIPPLE OVERWRITE detector name at 0x11ce6d614."},
        {"speed-editor.native.close-up","close_up","Close Up",
         "Close Up with native press and release behavior. Held Y-position behavior depends on the current editing context.",
         Lifecycle::PressRelease,{"press"},"Native selector 311; CLOSE UP detector 0x1046a90f0 and callback 0x1046c3800."},
        {"speed-editor.native.place-on-top","place_on_top","Place on Top",
         "Place on Top with native press and release behavior in the current editing context.",
         Lifecycle::PressRelease,{"press"},"Native selector 312; PLACE ON TOP detector 0x1046a92e8 and callback 0x1046c3aa0."},
        {"speed-editor.native.source-overwrite","src_owr","Source Overwrite",
         "Source Overwrite with native press and release behavior in the current editing context.",
         Lifecycle::PressRelease,{"press"},"Native selector 313; source overwrite in the verified native enqueue table."},
        {"speed-editor.native.roll","roll","Roll",
         "Hold to begin native Roll trimming, turn the dial to adjust, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Native begin 298(kind 3), update 307, end 306; Keyboard Roll transaction at 0x10469e800."},
        {"speed-editor.native.trim-in","trim_in","Trim In",
         "Hold to begin native trim-in, turn the dial to adjust and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 0 in speededitornativeoperation.h."},
        {"speed-editor.native.trim-out","trim_out","Trim Out",
         "Hold to begin native trim-out, turn the dial to adjust and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 1 in speededitornativeoperation.h."},
        {"speed-editor.native.slip-source","slip_src","Slip Source", "Hold and jog to slip the source.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 2 in speededitornativeoperation.h."},
        {"speed-editor.native.slip-destination","slip_dest","Slip Destination", "Hold and jog to slip the destination.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 3 in speededitornativeoperation.h."},
        {"speed-editor.native.transition-duration","trans_dur","Transition Duration", "Hold and jog to adjust transition duration.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 5 in speededitornativeoperation.h."},
        {"speed-editor.native.slide","roll","Slide", "Hold and jog to slide the selected clip.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 14 in speededitornativeoperation.h."},
        {"speed-editor.native.audio-level","audio_level","Audio Level",
         "Hold and turn the dial to adjust selected audio continuously.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 11 in speededitornativeoperation.h."},
        {"speed-editor.native.move","split","Move",
         "Hold to move selected clips horizontally, then release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Verified native UI operation kind 15 in speededitornativeoperation.h."},
        {"speed-editor.native.shuttle","shtl","Shuttle",
         "Selects native Shuttle mode; wheel behavior remains active after release and follows the native Shuttle response.",
         Lifecycle::SelectPersistentMode,{"press"},"Key 28 selects mode 2 through 0x1009b2240; native dial dispatch 598."},
        {"speed-editor.native.jog","jog","Jog",
         "Selects native Jog mode; subsequent wheel motion uses native processing, context and fractional accumulation.",
         Lifecycle::SelectPersistentMode,{"press"},"Key 29 selects mode 1 through 0x1009b2240; native dial processing 0x1009b06bc."},
        {"speed-editor.native.scroll","scrl","Scroll",
         "Uses native SCRL selection. The ordinary path selects mode 3; repeated selection and Replay Editor context have distinct native behavior.",
         Lifecycle::SelectPersistentMode,{"press"},"Key 30: mode 3 or device/debug-dependent selector 380; 0x1009b36ec and 0x1009b0240."}
    };
    return result;
}

inline const Descriptor *find(const QString &id) {
    for(const auto &entry:entries())if(entry.id==id)return &entry;
    return nullptr;
}

inline const Descriptor *forKey(const QString &key) {
    for(const auto &entry:entries())if(entry.key==key)return &entry;
    return nullptr;
}

inline bool accepts(const QString &id,const QString &gesture) {
    const auto entry=find(id);
    return entry && entry->supportedGestures.contains(gesture);
}

inline QString label(const QString &id) {
    const auto entry=find(id);
    return entry?entry->name:QString();
}

// Display/reveal metadata for an original physical-key gesture. These are not
// transferable device-operation descriptors; named hold transactions in particular
// do not establish independently assignable press/dial/release lifecycles.
// Evidence: doc/platforms/opengate-speed-editor-native-labels-20261112.md.
struct OriginalGesture {
    QString key,gesture,name,commandId;
};
inline const OriginalGesture *originalGesture(const QString &key,const QString &gesture) {
    static const QVector<OriginalGesture> labels{
        {"in","press","Mark In","markIn"},
        {"out","press","Mark Out","markOut"},
        {"in","double_press","Clear In","markResetIn"},
        {"out","double_press","Clear Out","markResetOut"},
        {"esc","double_press","Undo","editUndo"},
        {"full_view","press","Cinema Viewer","workspaceViewerModeCinemaViewer"},
        {"audio_level","double_press","Add Marker","markAddMarkerCurrentSelected"},
        {"trim_in","hold","Trim In",{}},
        {"trim_out","hold","Trim Out",{}},
        {"trans_dur","hold","Transition Duration",{}},
        {"audio_level","hold","Audio Level",{}},
        {"split","hold","Move",{}}
    };
    for(const auto &label:labels)if(label.key==key && label.gesture==gesture)return &label;
    return nullptr;
}
inline QString nativeCommandId(const QString &key,const QString &gesture) {
    if(const auto original=originalGesture(key,gesture))return original->commandId;
    const auto entry=forKey(key);
    // A secondary or unknown gesture must never reveal the primary operation.
    if(entry && (entry->supportedGestures.contains(gesture) ||
        (entry->lifecycle==Lifecycle::BeginDialEnd && (gesture=="hold_left" || gesture=="hold_right")) ||
        (entry->lifecycle==Lifecycle::SelectPersistentMode && (gesture=="left" || gesture=="right"))))return entry->id;
    return {};
}

// This describes inherited behavior at the original key, not compatibility for
// assigning a whole lifecycle to some other row. A ROLL dial update can be named
// here, while accepts(roll,"hold_left") remains false: that row is not the whole
// begin/update/end operation. Unrecovered gesture semantics stay explicit.
inline QString nativeLabel(const QString &key,const QString &gesture) {
    if(!speedEditorControlIds().contains(key) ||
       (!SpeedEditorProfile::gestures("actions").contains(gesture) &&
        !SpeedEditorProfile::gestures("mode").contains(gesture)))return {};
    if(const auto original=originalGesture(key,gesture))return original->name;
    const auto entry=forKey(key);
    if(entry && entry->supportedGestures.contains(gesture))return entry->name;
    if(entry && ((entry->lifecycle==Lifecycle::BeginDialEnd &&
                  (gesture=="hold_left" || gesture=="hold_right")) ||
                 (entry->lifecycle==Lifecycle::SelectPersistentMode &&
                  (gesture=="left" || gesture=="right"))))
        return entry->name+" — "+SpeedEditorProfile::gestureLabel(gesture);
    return "Native "+SpeedEditorProfile::gestureLabel(gesture).toLower()+" — "+speedEditorControlName(key);
}
}
