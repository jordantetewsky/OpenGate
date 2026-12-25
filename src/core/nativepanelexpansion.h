// SPDX-License-Identifier: MIT
#pragma once
#include "nativepanelposition.h"
#include "groupedpanelexpansion.h"

namespace Unbound {
// Expand the original widget inside Edit. The native slot keeps its layout
// position and the parking child becomes the temporary presentation surface.
class NativePanelExpansion {
public:
    QWidget *surface() const {
        return position.active() ? position.contentParking() : shell.surface();
    }
    bool begin(QWidget *panel, QWidget *page, const QRect &globalBounds) {
        if (surface() || !page || !panel || !panel->isVisible() ||
            !page->isAncestorOf(panel) || !globalBounds.isValid()) return false;
        const auto focus = focusedChild(panel);
        SourceTransportTransfer transport(panel, "native-expand");
        if (NativePanelPosition::usesNativeShell(panel)) {
            // Resolve positions these shells itself. Borrow their layout
            // without taking the shell out of its native parent.
            const QRect local(page->window()->mapFromGlobal(globalBounds.topLeft()), globalBounds.size());
            if (!shell.begin(panel, local)) return false;
            shell.surface()->setProperty("groupPanel", panel->objectName());
        } else {
            if (!position.acquire(panel, page).isEmpty()) return false;
            auto *host = position.contentParking();
            host->setObjectName("openGateExpandedPanel");
            host->setAutoFillBackground(true);
            setNativeGroupSurfaceClipping(host);
            host->setGeometry(QRect(page->mapFromGlobal(globalBounds.topLeft()), globalBounds.size()));
            panel->setGeometry(host->rect());
            panel->show();
        }
        surface()->show();
        surface()->raise();
        if (focus) focus->setFocus(Qt::OtherFocusReason);
        return true;
    }
    void fit() {
        if (position.active() && position.contentParking())
            position.content()->setGeometry(position.contentParking()->rect());
    }
    bool restore() {
        if (shell.surface()) {
            shell.surface()->setProperty("groupPanel", {});
            shell.restore();
            return true;
        }
        if (!position.active()) return true;
        const auto focus = focusedChild(position.content());
        SourceTransportTransfer transport(position.content(), "native-restore");
        if (!position.restore()) return false;
        if (focus) focus->setFocus(Qt::OtherFocusReason);
        return true;
    }
    void abandonForQuit() {
        position.abandonForQuit();
        shell.abandonForQuit();
    }
private:
    static QPointer<QWidget> focusedChild(QWidget *panel) {
        auto *focus = QApplication::focusWidget();
        return focus && (focus == panel || panel->isAncestorOf(focus)) ? focus : nullptr;
    }
    NativePanelPosition position;
    GroupedPanelExpansion shell;
};
}
