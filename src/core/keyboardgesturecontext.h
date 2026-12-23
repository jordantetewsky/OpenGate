// SPDX-License-Identifier: MIT
#pragma once
#include "nativeshortcutcontext.h"
#include "panelcommandcontext.h"
#include "pagecontext.h"

namespace Unbound {
// Determines whether a native command can claim a Double Tap in the current
// panel. Resolve's clip toggle is an unqualified Application action, but its
// edit operation belongs to the Edit timeline.
class KeyboardGestureContext {
public:
    static bool allowsDoubleTap(const QString &nativeId,QWidget *focus) {
        if(!focus)return false;
        const auto scope=nativeId=="clipToggleClipEnabled"
            ? NativeShortcutContext::Scope{"edit",{"frameConformTimelines"},true}
            : NativeShortcutContext::describe(nativeId);
        if(!scope.known)return true;
        if(!scope.page.isEmpty() && scope.page!=currentWorkspacePage(resolveMainWindow()))return false;
        if(scope.panels.isEmpty())return true;
        if(!PanelCommandContext::capture(focus,scope.panels).panel.isEmpty())return true;
        // The timeline's native canvas can remain focused after reparenting.
        if(scope.panels.contains("frameConformTimelines"))
            for(auto *widget=focus;widget;widget=panelParent(widget))
                if(widget->inherits("UiTiSequenceView"))return true;
        return false;
    }
};
}
