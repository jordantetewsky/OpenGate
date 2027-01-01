// SPDX-License-Identifier: MIT
#pragma once
#include <QVector>
#include <QString>
#include "speededitornativecommands.h"

namespace Unbound {
// These commands consume signed dial motion, rather than invoking a QAction.
struct SpeedEditorDialCommands {
    static constexpr auto zoomIn="timeline-zoom-in";
    static constexpr auto zoomOut="timeline-zoom-out";
    static constexpr auto zoomBoth="timeline-zoom";
    static constexpr auto move="speed-editor.native.move";
    static constexpr auto cycleSpeed="cycle-gesture-speed";
    static bool speedCommand(const QString &id) {
        return id==cycleSpeed;
    }
    static bool clipColor(const QString &id) {
        return id=="clip-color.selector" || id=="OpenGate - Clip Color Selector";
    }
    static bool drag(const QString &id) {
        return id==move || id=="vertical-drag-up" || id=="vertical-drag-down" ||
               id=="horizontal-drag-left" || id=="horizontal-drag-right";
    }
    static bool zoom(const QString &id) {
        return id==zoomIn || id==zoomOut || id==zoomBoth;
    }
    static bool edit(const QString &id) {
        if(!id.startsWith("speed-editor.native."))return false;
        const auto *entry=SpeedEditorNativeCommands::find(id);
        return entry && entry->lifecycle==SpeedEditorNativeCommands::Lifecycle::BeginDialEnd;
    }
    static bool contains(const QString &id) {
        return zoom(id) || drag(id) || edit(id);
    }
    static QVector<QPair<QString,QString>> additions() {
        return {{cycleSpeed,"Cycle Gesture Speed"},
                {"horizontal-drag-left","Horizontal Drag Left"},
                {"horizontal-drag-right","Horizontal Drag Right"},
                {zoomBoth,"Timeline Zoom"},{zoomIn,"Timeline Zoom In"},{zoomOut,"Timeline Zoom Out"}};
    }
};
}
