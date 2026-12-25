// SPDX-License-Identifier: MIT
#pragma once
#include "../../platform/clipcolorassignmentbackend.h"
#include "nativeclipcolorprofile.h"
#include "nativefairlightlanebinding.h"
#include "../../core/diagnostics.h"
#include <QSettings>

namespace Unbound::MacNativeColorDiagnostics {
inline QJsonObject profile() {
    const QSettings bundle(QCoreApplication::applicationDirPath() + "/../Info.plist",
                           QSettings::NativeFormat);
    return {{"resolve", bundle.value("CFBundleShortVersionString").toString()},
            {"resolve_build", bundle.value("CFBundleVersion").toString()},
            {"lane_document", bool(MacNativeColorDocumentTypes::resolve())},
            {"clip_document", bool(MacClipColor::profile())},
            {"clip_backend", bool(platformClipColorAssignmentBackend())}};
}

// Report a transition, never a per-frame sample. Keep the version alongside
// the evidence so a rotated log remains useful without the startup record.
class Fairlight {
public:
    void reset() { last={}; }
    void report(bool enabled, bool canvas, bool controls, bool sequence, bool laneHook,
                bool clipHook, const QString &read, int paints, bool rows) {
        const QJsonObject state{{"enabled",enabled},{"canvas",canvas},{"controls",controls},
            {"sequence",sequence},{"lane_hook",laneHook},{"clip_hook",clipHook},
            {"lane_record",read},{"lane_paints",paints},{"rows_ready",rows}};
        if (state==last) return;
        last=state;
        auto details=profile();
        const auto renderer=MacNativeFairlightLaneBinding::resolve();
        details["fairlight_image"]=bool(MacNativeFairlightColorImage::resolve());
        details["renderer"]=bool(renderer);
        details["clip_image_pair"]=renderer && renderer->clipPaint.has_value();
        for (auto it=state.begin(); it!=state.end(); ++it) details[it.key()]=it.value();
        logEvent("color.fairlight.profile", details);
    }
private:
    QJsonObject last;
};
}
