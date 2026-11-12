// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/panelcontrols.h"

namespace OpenGateTest {
// A failed startup may retain a managed preference while every actual panel
// is still native. A native shortcut's button activation must remain one edit.
template<class Check,class Settle>
void nativeFallbackChecks(QPushButton *inspector,QWidget *surface,int &nativeCalls,
                          Check check,Settle settle) {
    Unbound::WorkspaceSettings settings;
    settings.data={{"version",1},{"page","edit"},{"layout_mode","managed"}};
    check(settings.save(),"prepare isolated unmounted managed checkpoint");
    PanelControls controls;settle(600);
    {
        const QSignalBlocker blocked(inspector);
        inspector->setChecked(true);surface->show();
    }
    const int before=nativeCalls;
    inspector->click();settle(350);
    check(nativeCalls==before+1 && !surface->isVisible() && !inspector->isChecked(),
          "native Inspector shortcut closes once when no managed layout owns it");
    inspector->click();settle(350);
    check(nativeCalls==before+2 && surface->isVisible() && inspector->isChecked(),
          "next native Inspector shortcut opens once and stays open");
}
}
