// SPDX-License-Identifier: MIT
#pragma once
#include "colordisplaysettings.h"
#include "isolatednativeaction.h"
#include "nativeeditmenutarget.h"

namespace Unbound {
class MarkerSelectionMenu {
public:
    static void install(QMenu &menu,ColorDisplaySettings &settings) {
        QAction *before=nullptr;
        bool options=false;
        for(auto *action:menu.actions()) {
            if(action->objectName()=="openGateRulerMarkersInAllTracks")return;
            if(action->objectName()=="openGateMarkerLine")options=true;
            else if(options && !before)before=action;
            else if(!options && nativeEditActionLabel(action,"Select Clips"))before=action;
        }
        if(!options && nativeEditLabel(menu.title())!="Timeline" && menu.objectName()!="timeline")return;
        auto *toggle=IsolatedNativeAction::create("Include Ruler Markers in All-Track Selection",&menu,
            [display=QPointer<ColorDisplaySettings>(&settings)] {
                if(display)display->setRulerMarkersInAllTracks(!display->rulerMarkersInAllTracks());
            });
        toggle->setObjectName("openGateRulerMarkersInAllTracks");
        toggle->setCheckable(true);
        const auto sync=[toggle,&settings]{toggle->setChecked(settings.rulerMarkersInAllTracks());};
        settings.subscribe(toggle,[sync](bool){sync();});
        QObject::connect(toggle,&QAction::triggered,&settings,sync);
        sync();
        menu.insertAction(before,toggle);
        if(options)QObject::connect(&menu,&QMenu::aboutToHide,toggle,&QObject::deleteLater);
    }
};
}
