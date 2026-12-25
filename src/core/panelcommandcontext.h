// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QDialog>
#include <QPointer>
#include <QStringList>
#include "textediting.h"
#include "panelancestry.h"
namespace Unbound {
// Read-only panel resolution from existing command IDs and native/group ancestry.
// No panel registry, event filter, visibility writer or remembered hover target.
class PanelCommandContext {
public:
    static QStringList clipColorPanels() {
        return {"frameConformTimelines", "FL Timeline", "frameEditPageMediaPool",
                "frameAudioPanelMediaPoolContainer"};
    }
    struct Target {
        QString panel;
        QPointer<QWidget> surface;
        bool operator==(const Target &other) const { return panel==other.panel && surface==other.surface; }
    };
    static Target capture(const QStringList &ids) {
        return capture(QApplication::focusWidget(),ids);
    }
    static Target capture(QWidget *focus,const QStringList &ids) {
        if (!focus || !focus->isVisible() || !focus->isEnabled()) return {};
        for (auto widget=focus;widget;widget=panelParent(widget)) {
            const auto grouped=widget->property("groupPanel").toString();
            if (ids.contains(grouped)) return {grouped,widget};
            if (ids.contains(widget->objectName())) return {widget->objectName(),widget};
            if (widget->isWindow() && !widget->graphicsProxyWidget()) break;
        }
        return {};
    }
    static QString blocked() {
        const auto active=QApplication::activeWindow();
        if (!active) return "no-active-window";
        if (qobject_cast<QDialog *>(active) || active->property("unboundShortcutEditor").toBool() || QApplication::activeModalWidget()) return "dialog-active";
        if (QApplication::activePopupWidget()) return "menu-active";
        if (nativeShortcutEditing()) return "native-shortcut-editing";
        if (textEditor(QApplication::focusWidget())) return "text-editing";
        return {};
    }
    // The native shortcut recorder is painted inside a QTreeView, not a text
    // field. Reparenting its dialog as Qt::Widget must not expose input to
    // workspace commands just because the active top-level host is QWidget.
    static bool nativeShortcutEditing(QWidget *focus=QApplication::focusWidget()) {
        for(auto widget=focus;widget;widget=panelParent(widget)) {
            if(widget->inherits("UiActionsEditorDialogImp") ||
               (widget->objectName()=="UiActionsEditorDialog" && qobject_cast<QDialog *>(widget)))return true;
            if(widget->isWindow() && !widget->graphicsProxyWidget())break;
        }
        return false;
    }
    static bool allows(const QString &scope,const Target &target) {
        return scope.isEmpty() || (!target.panel.isEmpty() && target.surface &&
            target.surface->isVisible() && (scope=="*" || scope==target.panel));
    }
    static bool overlaps(const QString &a,const QString &b) {
        return a.isEmpty() || b.isEmpty() || a=="*" || b=="*" || a==b;
    }
};
}
