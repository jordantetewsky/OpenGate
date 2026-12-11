// SPDX-License-Identifier: MIT
#pragma once
#include <QAction>
#include <QRegularExpression>

namespace Unbound {
// Shared ownership policy for Resolve's existing OpenGate workflow actions.
inline bool nativeOpenGateWorkflowAction(QObject *object)
{
    const auto action = qobject_cast<QAction *>(object);
    return action && action->objectName().startsWith("workspaceWIPlugins_") &&
           action->text().startsWith("OpenGate - ");
}
inline QString nativeColorSwatchCommandId(const QString &label) {
    static const QRegularExpression row(
        R"(^OpenGate - Timeline Clip Color-.+ \[([A-Za-z0-9_-]{1,100})\]$)");
    const auto match = row.match(label);
    return match.hasMatch() && !match.captured(1).startsWith("native-")
        ? "clip-color.timeline.preset." + match.captured(1) : QString();
}
}
