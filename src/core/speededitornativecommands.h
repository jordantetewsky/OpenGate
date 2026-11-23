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
         Lifecycle::PressRelease,{"press"},"Native selector 313; SOURCE OVERWRITE detector 0x1046a9494; consumer 0x102d0d2b4."},
        {"speed-editor.native.trim-in","trim_in","Trim In",
         "Hold to begin native Trim In, turn the dial to adjust, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Native kind 1: begin 296, update 307, end 306; result-3 callback 0x1046c1f54; Keyboard Trim In transaction."},
        {"speed-editor.native.trim-out","trim_out","Trim Out",
         "Hold to begin native Trim Out, turn the dial to adjust, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Native kind 2: begin 297, update 307, end 306; result-3 callback 0x1046c1fec; Keyboard Trim Out transaction."},
        {"speed-editor.native.slip-source","slip_src","Slip Source",
         "Hold to begin native Slip Source, turn the dial to adjust, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Raw 12: kind 4, begin 299, update 307, end 306; 0x10469e248 selects transaction kind 2, Keyboard Slip Source."},
        {"speed-editor.native.slip-destination","slip_dest","Slip Destination",
         "Hold to begin native Slip Destination, turn the dial to adjust, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Raw 13: kind 5, begin 300, update 307, end 306; 0x10469e61c selects transaction kind 3, Keyboard Slip Destination."},
        {"speed-editor.native.transition-duration","trans_dur","Transition Duration",
         "Hold to begin native Transition Duration adjustment, turn the dial, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Native kind 8: begin 303, update 307, end 306; result-3 callback 0x1046c2148; Keyboard Transition Duration transaction."},
        {"speed-editor.native.audio-level","audio_level","Audio Level",
         "Hold to begin native Audio Level adjustment, turn the dial, and release to complete. Double press remains a separate Add Marker gesture.",
         Lifecycle::BeginDialEnd,{"hold"},"Raw 44: kind 13, begin 362, update 307, end 306; result-3 callback 0x1046c5ef8; Audio Level transaction."},
        {"speed-editor.native.roll","roll","Roll",
         "Hold to begin native Roll trimming, turn the dial to adjust, and release to complete.",
         Lifecycle::BeginDialEnd,{"hold"},"Native begin 298(kind 3), update 307, end 306; Keyboard Roll transaction at 0x10469e800."},
        {"speed-editor.native.move","split","Move",
         "Hold and turn the dial to move selected clips with Resolve's native target selection and linked-clip behavior.",
         Lifecycle::BeginDialEnd,{"hold"},"Raw 47 held kind 19; begin 366, update 307, end 306; native UI kind 15 and target collector 0x1046acfc8."},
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
    if(!entry)return false;
    if(entry->lifecycle==Lifecycle::BeginDialEnd &&
       (gesture=="hold_left" || gesture=="hold_right" || gesture=="left" || gesture=="right"))return true;
    return entry->supportedGestures.contains(gesture);
}

inline QStringList operationRows(const QString &id,const QString &gesture) {
    const auto entry=find(id);
    if(!entry || entry->lifecycle!=Lifecycle::BeginDialEnd)return {};
    if(gesture=="left" || gesture=="right")return {"left","right"};
    if(gesture=="hold" || gesture=="hold_left" || gesture=="hold_right")return {"hold","hold_left","hold_right"};
    return {};
}

inline QString label(const QString &id) {
    const auto entry=find(id);
    return entry?entry->name:QString();
}

// Display/reveal metadata for an original physical-key gesture. These are not
// transferable device-operation descriptors; named hold transactions in particular
// do not establish independently assignable press/dial/release lifecycles.
// Evidence: doc/platforms/opengate-speed-editor-native-labels-20261112.md and
// build/speed-editor-native-names-20261121/findings.json. IN/OUT double presses
// clear individual marks; the paired IN+OUT operation independently clears both.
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
        {"slip_src","hold","Slip Source",{}},
        {"slip_dest","hold","Slip Destination",{}},
        {"trans_dur","hold","Transition Duration",{}},
        {"audio_level","hold","Audio Level",{}},
        {"split","hold","Move",{}}
    };
    for(const auto &label:labels)if(label.key==key && label.gesture==gesture)return &label;
    return nullptr;
}
inline QString nativeCommandId(const QString &key,const QString &gesture) {
    if(const auto original=originalGesture(key,gesture);original && !original->commandId.isEmpty())
        return original->commandId;
    const auto entry=forKey(key);
    // A secondary or unknown gesture must never reveal the primary operation.
    if(entry && (entry->supportedGestures.contains(gesture) ||
        (entry->lifecycle==Lifecycle::BeginDialEnd && (gesture=="hold_left" || gesture=="hold_right")) ||
        (entry->lifecycle==Lifecycle::SelectPersistentMode && (gesture=="left" || gesture=="right"))))return entry->id;
    return {};
}

// Native detector names identify operation families, not every gesture's effect.
// Only originalGesture/Descriptor above supplies an exact action/lifecycle. This
// display-only fallback adds no command identity or assignment compatibility.
inline QString operationFamily(const QString &key) {
    if(key=="split")return "Split";
    if(const auto entry=forKey(key))return entry->name;
    struct Family {const char *key,*name;};
    // Literal addresses and handler paths: native-labels-20261112.md. The CAM
    // detector formats CAM %1; consumer selectors 370..378 supply indices 0..8.
    static const Family families[]{
        {"in","Mark In"},{"out","Mark Out"},{"esc","Escape"},
        {"full_view","Full View"},{"trans","Transition"},{"split","Split"},
        {"snap","Snap"},{"audio_only","Audio Only"},{"source","Source"},
        {"live_owr","Live Overwrite"},
        // Raw 31 dispatches action enum 1. Its Cut fallback resolves
        // workspaceShowPanelSyncBin; other branches manipulate viewer state.
        // This proves a family name, not a universal QAction/gesture alias.
        {"sync_bin","Sync Bin"},
        // Native transition menu data 1/23 is named Dissolve/Smooth Cut and
        // matches the direct Edit handlers. Context/default variants remain
        // native behavior, so these are family labels without callable IDs.
        {"dis","Dissolve"},{"smth_cut","Smooth Cut"}
    };
    for(const auto &family:families)if(key==family.key)return family.name;
    for(int camera=1;camera<=9;++camera)
        if(key==QString("cam_%1").arg(camera))return QString("Camera %1").arg(camera);
    return {};
}

// This describes inherited behavior at the original key, not compatibility for
// assigning a whole lifecycle to some other row. A ROLL dial update can be named
// here. Transferable operations link their held/directional assignment rows;
// each row is not an independent begin/update/end operation. Unrecovered gesture
// semantics stay explicit.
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
    const auto family=operationFamily(key);
    return "Native "+SpeedEditorProfile::gestureLabel(gesture).toLower()+" — "+
        (family.isEmpty()?speedEditorControlName(key):family);
}
}
