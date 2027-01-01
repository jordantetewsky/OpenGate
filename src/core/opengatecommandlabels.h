// SPDX-License-Identifier: MIT
#pragma once
#include <QStringList>

namespace Unbound::OpenGateCommandLabels {
inline const QString commands="OpenGate Commands";
inline const QString panels="OpenGate Panels";
inline const QString speed="Speed Editor";
inline QString group(const QString &name) {
    if(!name.startsWith("OpenGate - "))return {};
    if(name.startsWith("OpenGate - Speed Editor - "))return speed;
    if(name.startsWith("OpenGate - Show-Hide ") || name.startsWith("OpenGate - Maximize-Restore ") ||
       name.startsWith("OpenGate - Panel Content Scale-"))return panels;
    return commands;
}
inline QString label(const QString &name) {
    if(name=="OpenGate - Show-Hide Gesture Monitor")return "Show-Hide Input Monitor";
    if(name=="OpenGate - Maximize-Restore Gesture Monitor")return "Maximize-Restore Input Monitor";
    if(name=="OpenGate - Edit - Stabilize")return "Stabilize Clip";
    if(name=="OpenGate - Edit - Toggle Fixed Playhead")return "Fixed Playhead";
    for(const auto &prefix:QStringList{"OpenGate - Speed Editor - ","OpenGate - Edit - ","OpenGate - "})
        if(name.startsWith(prefix))return name.mid(prefix.size());
    return name;
}
}
