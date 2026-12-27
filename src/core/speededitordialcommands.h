// SPDX-License-Identifier: MIT
#pragma once
#include <QVector>
#include <QString>

namespace Unbound {
// These commands consume signed dial motion, rather than invoking a QAction.
struct SpeedEditorDialCommands {
    static constexpr auto zoomIn="timeline-zoom-in";
    static constexpr auto zoomOut="timeline-zoom-out";
    static constexpr auto zoomBoth="timeline-zoom";
    static bool zoom(const QString &id) {
        return id==zoomIn || id==zoomOut || id==zoomBoth;
    }
    static bool contains(const QString &id) {
        return zoom(id) || id=="vertical-drag-up" || id=="vertical-drag-down" ||
               id=="horizontal-drag-left" || id=="horizontal-drag-right";
    }
    static QVector<QPair<QString,QString>> additions() {
        return {{"horizontal-drag-left","Horizontal Drag Left"},
                {"horizontal-drag-right","Horizontal Drag Right"},
                {zoomBoth,"Timeline Zoom"},{zoomIn,"Timeline Zoom In"},{zoomOut,"Timeline Zoom Out"}};
    }
};
}
